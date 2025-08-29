#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <array>
using boost::asio::ip::tcp;

int main() {
    try {
        boost::asio::io_context io;
        tcp::resolver resolver(io);
        auto endpoints = resolver.resolve("127.0.0.1", "12345");
        tcp::socket socket(io);
        boost::asio::connect(socket, endpoints);

        std::cout << "Connected to server!\n";
        std::cout << "Private message: /msg <client_id> <message>\n";
        std::cout << "List clients: /list\n";

        for (std::string line; std::getline(std::cin, line);) {
            line.push_back('\n');
            boost::asio::write(socket, boost::asio::buffer(line));

            std::array<char,1024> buf{};
            boost::system::error_code ec;
            std::size_t n = socket.read_some(boost::asio::buffer(buf), ec);
            if (ec) {
                std::cerr << "Read error: " << ec.message() << std::endl;
                break;
            }
            std::cout << std::string(buf.data(), n);
        }
    } catch (const std::exception& e) {
        std::cerr << "Client exception: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
