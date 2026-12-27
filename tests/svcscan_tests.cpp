/*
* @file
*     svcscan_tests.cpp
* @brief
*     Unit and loopback integration tests for SvcScan.
*/
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // !WIN32_LEAN_AND_MEAN

#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <boost/asio/buffer.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/ssl/context.hpp>
#include <boost/asio/ssl/stream.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/asio/write.hpp>
#include <boost/json/object.hpp>
#include <boost/json/parse.hpp>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>
#include "includes/console/arg_parser.h"
#include "includes/console/args.h"
#include "includes/inet/scanners/tcp_scanner.h"
#include "includes/inet/scanners/tls_scanner.h"
#include "includes/inet/services/svc_info.h"
#include "includes/inet/services/svc_table.h"
#include "includes/inet/sockets/endpoint.h"
#include "includes/inet/sockets/host_state.h"
#include "includes/inet/sockets/tls_client.h"
#include "includes/resources/resource.h"
#include "includes/resources/text_rc.h"
#include "includes/utils/json.h"
#include "includes/utils/timer.h"

namespace
{
    using namespace scan;
    namespace tcp = asio::ip;

    struct TestContext
    {
        int passed{0};
        int failed{0};
    };

    void check(bool condition, const std::string& message)
    {
        if (!condition)
        {
            throw std::runtime_error(message);
        }
    }

    template<class Fn>
    void run_test(TestContext& ctx, const std::string& name, Fn&& fn)
    {
        try
        {
            fn();
            ++ctx.passed;
            std::cout << "[PASS] " << name << "\n";
        }
        catch (const std::exception& ex)
        {
            ++ctx.failed;
            std::cerr << "[FAIL] " << name << ": " << ex.what() << "\n";
        }
    }

    struct SelfSignedCert
    {
        std::string cert_pem;
        std::string key_pem;
    };

    SelfSignedCert generate_self_signed_cert()
    {
        std::unique_ptr<EVP_PKEY, decltype(&::EVP_PKEY_free)> pkey{
            ::EVP_RSA_gen(2048),
            &::EVP_PKEY_free
        };
        check(pkey != nullptr, "Failed to generate RSA keypair");

        std::unique_ptr<X509, decltype(&::X509_free)> x509{
            ::X509_new(),
            &::X509_free
        };
        check(x509 != nullptr, "Failed to allocate X509");

        ::ASN1_INTEGER_set(::X509_get_serialNumber(x509.get()), 1);
        ::X509_gmtime_adj(::X509_get_notBefore(x509.get()), 0);
        ::X509_gmtime_adj(::X509_get_notAfter(x509.get()), 3600L * 24L);
        ::X509_set_pubkey(x509.get(), pkey.get());

        X509_NAME* name{::X509_get_subject_name(x509.get())};
        ::X509_NAME_add_entry_by_txt(name, "O", MBSTRING_ASC,
            reinterpret_cast<const unsigned char*>("SvcScanTest"), -1, -1, 0);
        ::X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC,
            reinterpret_cast<const unsigned char*>("localhost"), -1, -1, 0);
        ::X509_set_issuer_name(x509.get(), name);

        check(::X509_sign(x509.get(), pkey.get(), ::EVP_sha256()) > 0,
              "Failed to sign X509 certificate");

        auto bio_to_string = [](BIO* bio) -> std::string
        {
            char* data{nullptr};
            const long len{BIO_get_mem_data(bio, &data)};
            return (len > 0 && data != nullptr) ? std::string(data, static_cast<size_t>(len)) : "";
        };

        std::unique_ptr<BIO, decltype(&::BIO_free)> cert_bio{
            ::BIO_new(::BIO_s_mem()),
            &::BIO_free
        };
        std::unique_ptr<BIO, decltype(&::BIO_free)> key_bio{
            ::BIO_new(::BIO_s_mem()),
            &::BIO_free
        };

        check(::PEM_write_bio_X509(cert_bio.get(), x509.get()) == 1, "PEM_write_bio_X509 failed");
        check(::PEM_write_bio_PrivateKey(key_bio.get(), pkey.get(), nullptr, nullptr, 0, nullptr, nullptr) == 1,
              "PEM_write_bio_PrivateKey failed");

        return {bio_to_string(cert_bio.get()), bio_to_string(key_bio.get())};
    }

    port_t reserve_closed_port()
    {
        io_context_t io_ctx;
        tcp::tcp::acceptor acceptor{io_ctx, tcp::tcp::endpoint{tcp::make_address_v4("127.0.0.1"), 0}};
        const port_t port{acceptor.local_endpoint().port()};
        acceptor.close();
        return port;
    }

    class LoopbackHttpServer
    {
    public:
        explicit LoopbackHttpServer(bool use_tls, const SelfSignedCert* cert = nullptr)
            : m_use_tls{use_tls},
              m_acceptor{m_io_ctx, tcp::tcp::endpoint{tcp::make_address_v4("127.0.0.1"), 0}}
        {
            if (m_use_tls)
            {
                check(cert != nullptr, "TLS server requires certificate");
                m_ssl_ctx = std::make_unique<ssl::context>(ssl::context::tls_server);
                m_ssl_ctx->use_certificate_chain(asio::buffer(cert->cert_pem));
                m_ssl_ctx->use_private_key(asio::buffer(cert->key_pem), ssl::context::pem);
            }
            m_port = m_acceptor.local_endpoint().port();
            m_thread = std::thread{[this]() { run(); }};
        }

        ~LoopbackHttpServer()
        {
            stop();
        }

        port_t port() const noexcept { return m_port; }

        std::string last_request() const
        {
            std::scoped_lock lock{m_req_mtx};
            return m_last_request;
        }

        void stop()
        {
            if (!m_stopped.exchange(true))
            {
                boost::system::error_code ec;
                m_acceptor.close(ec);
                m_io_ctx.stop();
                if (m_thread.joinable())
                {
                    m_thread.join();
                }
            }
        }

    private:
        template<class Stream>
        void handle_http(Stream& stream)
        {
            asio::streambuf req_buf;
            boost::system::error_code ec;
            asio::read_until(stream, req_buf, "\r\n\r\n", ec);
            if (!ec)
            {
                std::istream is(&req_buf);
                std::ostringstream oss;
                oss << is.rdbuf();
                {
                    std::scoped_lock lock{m_req_mtx};
                    m_last_request = oss.str();
                }

                const std::string body{"ok"};
                const std::string resp =
                    "HTTP/1.1 200 OK\r\n"
                    "Server: SvcScanTestServer\r\n"
                    "Content-Length: " + std::to_string(body.size()) + "\r\n"
                    "Connection: close\r\n\r\n" + body;
                asio::write(stream, asio::buffer(resp), ec);
            }
        }

        void run()
        {
            while (!m_stopped.load())
            {
                boost::system::error_code ec;
                tcp::tcp::socket sock{m_io_ctx};
                m_acceptor.accept(sock, ec);
                if (ec)
                {
                    break;
                }

                if (m_use_tls)
                {
                    ssl::stream<tcp::tcp::socket> tls_sock{std::move(sock), *m_ssl_ctx};
                    tls_sock.handshake(ssl::stream_base::server, ec);
                    if (!ec)
                    {
                        handle_http(tls_sock);
                        tls_sock.shutdown(ec);
                    }
                }
                else
                {
                    handle_http(sock);
                    sock.shutdown(tcp::tcp::socket::shutdown_both, ec);
                }
            }
        }

        bool m_use_tls;
        std::atomic_bool m_stopped{false};
        io_context_t m_io_ctx;
        tcp::tcp::acceptor m_acceptor;
        std::unique_ptr<ssl::context> m_ssl_ctx;
        port_t m_port{0};
        mutable std::mutex m_req_mtx;
        std::string m_last_request;
        std::thread m_thread;
    };

    void test_arg_parser_valid()
    {
        char exe[] = "svcscan.exe";
        char f1[] = "-vsj";
        char f2[] = "-p";
        char f3[] = "80,443,20-22";
        char f4[] = "--curl";
        char f5[] = "/health";
        char f6[] = "-T";
        char f7[] = "4";
        char f8[] = "-t";
        char f9[] = "1500";
        char target[] = "127.0.0.1";
        char* argv[] = {exe, f1, f2, f3, f4, f5, f6, f7, f8, f9, target};

        ArgParser parser;
        check(parser.parse(11, argv), "Valid CLI arguments should parse");
        check(parser.args.verbose, "Verbose flag should be set");
        check(parser.args.tls_enabled, "SSL flag should be set");
        check(parser.args.out_json, "JSON flag should be set");
        check(parser.args.curl, "Curl flag should be set");
        check(parser.args.uri == "/health", "URI should be /health");
        check(parser.args.threads == 4, "Thread count should be 4");
        check(static_cast<uint_t>(parser.args.timeout) == 1500U, "Timeout should be 1500ms");
        check(parser.args.ports.size() == 5, "Should expand 80,443,20-22 to 5 ports");
        check(parser.args.target.addr() == "127.0.0.1", "Target IP should be 127.0.0.1");
    }

    void test_arg_parser_invalid()
    {
        char exe[] = "svcscan.exe";
        char f1[] = "-p";
        char f2[] = "443-80";
        char target[] = "127.0.0.1";
        char* argv[] = {exe, f1, f2, target};

        ArgParser parser;
        check(!parser.parse(4, argv), "Reversed port range 443-80 should fail validation");
    }

    void test_svc_info_and_json_report()
    {
        SvcInfo ssh{Endpoint{"127.0.0.1", 22}, "SSH-2.0-OpenSSH_9.6\r\n", HostState::open};
        check(ssh.service == "ssh (2.0)", "Banner should parse service as ssh (2.0)");
        check(ssh.summary == "OpenSSH 9.6", "Banner should parse summary as OpenSSH 9.6");

        ssh.parse_csv_line("\"22\",\"tcp\",\"ssh\",\"Secure Shell Protocol\"");
        check(ssh.service == "ssh (2.0)", "parse_csv_line must preserve non-empty service");

        SvcInfo tls_http{Endpoint{"127.0.0.1", 443}, HostState::open};
        tls_http.service = "https (1.1)";
        tls_http.summary = "nginx";
        tls_http.cipher = "TLS_AES_256_GCM_SHA384";
        tls_http.issuer = "O=SvcScanTest, CN=localhost";
        tls_http.subject = "O=SvcScanTest, CN=localhost";

        auto argsp = std::make_shared<Args>();
        argsp->exe_path = "svcscan.exe";
        argsp->argv = List<string>{"-s", "localhost", "443,22"};

        SvcTable table{"localhost", argsp, List<SvcInfo>{tls_http, ssh}};
        check(table.values()[0].port() == 22, "SvcTable should sort ports ascending");
        check(table.values()[1].port() == 443, "SvcTable second port should be 443");

        Timer timer;
        timer.start();
        timer.stop();
        const json::object_t report{json::scan_report(table, timer)};
        check(json::valid_schema(report), "Generated JSON report must match valid_schema");

        const auto& services = report.at("scanResults").as_object().at("services").as_array();
        check(services.size() == 2, "JSON report should contain 2 services");
        const auto& https_obj = services[1].as_object();
        check(https_obj.at("cipherSuite").as_string() == "TLS_AES_256_GCM_SHA384",
              "JSON must include cipherSuite");
        check(https_obj.at("x509Subject").as_string() == "O=SvcScanTest, CN=localhost",
              "JSON must include x509Subject");
    }

    void test_tls_client_self_signed_cert()
    {
        const SelfSignedCert cert{generate_self_signed_cert()};
        LoopbackHttpServer tls_server{true, &cert};

        auto argsp = std::make_shared<Args>();
        argsp->target = Hostname{"localhost"};
        argsp->timeout = 2000_ms;
        argsp->ports = List<port_t>{tls_server.port()};

        auto rcp = std::make_shared<TextRc>(CSV_DATA);
        io_context_t io_ctx;
        TlsClient client{io_ctx, argsp, rcp};
        client.connect(tls_server.port());

        check(client.tcp_connected(), "TlsClient tcp_connected() should be true");
        check(client.is_connected(), "TlsClient should connect to self-signed TLS server");
        check(!client.svcinfo().cipher.empty(), "TlsClient should populate cipher suite");
        check(client.svcinfo().issuer.find("SvcScanTest") != std::string::npos,
              "TlsClient should extract X.509 issuer even for self-signed certs");
        check(client.svcinfo().subject.find("localhost") != std::string::npos,
              "TlsClient should extract X.509 subject even for self-signed certs");

        const Response<> resp{client.request(verb_t::get, "localhost", "/")};
        check(resp.valid() && resp.status_code() == 200U,
              "TlsClient HTTPS GET should return 200 OK");

        client.disconnect();
        client.close();
    }

    void test_tls_client_rejects_plaintext_port()
    {
        LoopbackHttpServer plain_server{false};

        auto argsp = std::make_shared<Args>();
        argsp->target = Hostname{"localhost"};
        argsp->timeout = 1000_ms;
        argsp->ports = List<port_t>{plain_server.port()};

        auto rcp = std::make_shared<TextRc>(CSV_DATA);
        io_context_t io_ctx;
        TlsClient client{io_ctx, argsp, rcp};
        client.connect(plain_server.port());

        check(client.tcp_connected(), "TCP connection to plaintext port should succeed");
        check(!client.is_connected(),
              "TlsClient must report disconnected when TLS handshake fails on plaintext port");
        client.close();
    }

    void test_tls_scanner_mixed_ports_and_host_header()
    {
        const SelfSignedCert cert{generate_self_signed_cert()};
        LoopbackHttpServer tls_server{true, &cert};
        LoopbackHttpServer plain_server{false};
        const port_t closed_port{reserve_closed_port()};

        const std::filesystem::path report_path{
            std::filesystem::canonical(std::filesystem::temp_directory_path()) / "svcscan_test_report.json"
        };
        std::error_code fs_ec;
        std::filesystem::remove(report_path, fs_ec);

        auto argsp = std::make_shared<Args>();
        argsp->target = Hostname{"localhost"};
        argsp->tls_enabled = true;
        argsp->out_json = true;
        argsp->out_path = report_path.string();
        argsp->timeout = 3500_ms;
        argsp->threads = 4;
        argsp->ports = List<port_t>{tls_server.port(), plain_server.port(), closed_port};

        io_context_t io_ctx;
        TlsScanner scanner{io_ctx, argsp};
        scanner.scan();

        check(std::filesystem::exists(report_path), "TlsScanner should write JSON report");

        std::ifstream ifs{report_path};
        std::ostringstream oss;
        oss << ifs.rdbuf();
        ifs.close();
        std::filesystem::remove(report_path, fs_ec);

        const auto parsed = boost::json::parse(oss.str()).as_object();
        check(json::valid_schema(parsed), "Saved JSON report schema should be valid");

        const auto& services = parsed.at("scanResults").as_object().at("services").as_array();
        check(services.size() == 3, "Report should include all 3 scanned ports");

        bool found_tls{false};
        bool found_plain{false};
        bool found_closed{false};

        for (const auto& entry : services)
        {
            const auto& svc = entry.as_object();
            const auto port = static_cast<port_t>(svc.at("port").as_int64());

            if (port == tls_server.port())
            {
                found_tls = true;
                check(svc.at("state").as_string() == "open", "TLS port must be open");
                check(svc.at("service").as_string() == "https (1.1)",
                      "TLS HTTP service must be labeled https (1.1)");
                check(svc.contains("cipherSuite") && !svc.at("cipherSuite").as_string().empty(),
                      "TLS port must include cipherSuite");
                check(svc.contains("x509Issuer") &&
                      std::string(svc.at("x509Issuer").as_string()).find("SvcScanTest") != std::string::npos,
                      "TLS port must include x509Issuer");
                check(svc.contains("httpInfo"), "TLS port must include httpInfo");
                const auto& req_headers = svc.at("httpInfo").as_object()
                                              .at("request").as_object()
                                              .at("headers").as_object();
                check(req_headers.at("Host").as_string() == "localhost",
                      "HTTP Host header must use hostname 'localhost', not IP");
            }
            else if (port == plain_server.port())
            {
                found_plain = true;
                check(svc.at("state").as_string() == "open", "Plain HTTP port must be open");
                check(svc.at("service").as_string() == "http (1.1)",
                      "Plain HTTP fallback must report http (1.1)");
                check(!svc.contains("cipherSuite"),
                      "Plain HTTP port must not report cipherSuite");
            }
            else if (port == closed_port)
            {
                found_closed = true;
                check(svc.at("state").as_string() == "closed", "Closed port must be closed");
            }
        }

        check(found_tls && found_plain && found_closed,
              "All three ports (TLS, plain HTTP fallback, closed) must be accounted for");
        check(tls_server.last_request().find("Host: localhost\r\n") != std::string::npos,
              "Server must actually receive Host: localhost");
    }
}

int main()
{
    TestContext ctx;

    run_test(ctx, "ArgParser valid options and port ranges", test_arg_parser_valid);
    run_test(ctx, "ArgParser rejects reversed port range", test_arg_parser_invalid);
    run_test(ctx, "SvcInfo banner/CSV parsing and JSON report", test_svc_info_and_json_report);
    run_test(ctx, "TlsClient self-signed certificate extraction", test_tls_client_self_signed_cert);
    run_test(ctx, "TlsClient rejects plaintext port handshake", test_tls_client_rejects_plaintext_port);
    run_test(ctx, "TlsScanner mixed TLS/HTTP/closed ports & Host header", test_tls_scanner_mixed_ports_and_host_header);

    std::cout << "\nSummary: " << ctx.passed << " passed, " << ctx.failed << " failed.\n";
    return ctx.failed == 0 ? 0 : 1;
}
