#include <boost/asio.hpp>
#include <iostream>
#include <memory>
#include <array>
#include <set>
#include <mutex>
#include <string>
#include <ctime>

using boost::asio::ip::tcp;

class Logger {
public:
    void log(const std::string& msg) {
        std::lock_guard<std::mutex> lock(mtx_);
        std::time_t t = std::time(nullptr);
        std::cout << "[" << std::ctime(&t) << "] " << msg << std::endl;
    }
private:
    std::mutex mtx_;
};

class Session : public std::enable_shared_from_this<Session> {
    tcp::socket socket_;
    std::array<char, 1024> data_{};
    std::string client_id_;
    std::set<std::shared_ptr<Session>>& clients_;
    std::mutex& clients_mtx_;
    Logger& logger_;

public:
    Session(tcp::socket socket, std::set<std::shared_ptr<Session>>& clients, std::mutex& mtx, Logger& logger)
        : socket_(std::move(socket)), clients_(clients), clients_mtx_(mtx), logger_(logger)
    {
        client_id_ = socket_.remote_endpoint().address().to_string() + ":" +
                     std::to_string(socket_.remote_endpoint().port());
    }

    void start() {
        {
            std::lock_guard<std::mutex> lock(clients_mtx_);
            clients_.insert(shared_from_this());
        }
        logger_.log("Client connected: " + client_id_);
        do_read();
    }

    void deliver(const std::string& msg) {
        auto self = shared_from_this();
        boost::asio::async_write(socket_, boost::asio::buffer(msg),
            [this, self](boost::system::error_code ec, std::size_t) {});
    }

private:
    void do_read() {
        auto self = shared_from_this();
        socket_.async_read_some(boost::asio::buffer(data_),
            [this, self](boost::system::error_code ec, std::size_t n) {
                if (!ec) {
                    std::string msg(data_.data(), n);
                    handle_message(msg);
                    do_read();
                } else {
                    logger_.log("Client disconnected: " + client_id_);
                    std::lock_guard<std::mutex> lock(clients_mtx_);
                    clients_.erase(self);
                }
            });
    }

    void handle_message(const std::string& msg) {
        if (msg.rfind("/msg", 0) == 0) {
            size_t space1 = msg.find(' ');
            size_t space2 = msg.find(' ', space1 + 1);
            if (space1 != std::string::npos && space2 != std::string::npos) {
                std::string target_id = msg.substr(space1 + 1, space2 - space1 - 1);
                std::string message = msg.substr(space2 + 1);
                bool found = false;
                std::lock_guard<std::mutex> lock(clients_mtx_);
                for (auto &c : clients_) {
                    if (c->client_id_ == target_id) {
                        c->deliver("[Private from " + client_id_ + "]: " + message);
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    deliver("Client not found: " + target_id + "\n");
                }
                logger_.log("Private from " + client_id_ + " to " + target_id + ": " + message);
                return;
            }
        }

        if (msg.rfind("/list", 0) == 0) {
            std::lock_guard<std::mutex> lock(clients_mtx_);
            std::string list_msg = "Connected clients:\n";
            for (auto &c : clients_) {
                list_msg += "- " + c->client_id_ + "\n";
            }
            deliver(list_msg);
            return;
        }

        std::lock_guard<std::mutex> lock(clients_mtx_);
        for (auto &c : clients_) {
            if (c.get() != this)
                c->deliver("[Broadcast from " + client_id_ + "]: " + msg);
        }
        logger_.log("Broadcast from " + client_id_ + ": " + msg);
    }
};

class Server {
    tcp::acceptor acceptor_;
    std::set<std::shared_ptr<Session>> clients_;
    std::mutex clients_mtx_;
    Logger logger_;
public:
    Server(boost::asio::io_context& io, unsigned short port)
        : acceptor_(io, tcp::endpoint(tcp::v4(), port))
    {
        do_accept();
        logger_.log("Server listening on port " + std::to_string(port));
    }

private:
    void do_accept() {
        acceptor_.async_accept([this](boost::system::error_code ec, tcp::socket socket){
            if (!ec) {
                std::make_shared<Session>(std::move(socket), clients_, clients_mtx_, logger_)->start();
            }
            do_accept();
        });
    }
};

int main() {
    try {
        boost::asio::io_context io;
        Server s(io, 12345);
        io.run();
    } catch (const std::exception& e) {
        std::cerr << "Server exception: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
