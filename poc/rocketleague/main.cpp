#include <utility>
#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    namespace net = boost::asio;
    namespace beast = boost::beast;
    namespace ws = beast::websocket;
    using tcp = net::ip::tcp;
    const std::string port = argc > 1 ? argv[1] : "49124";
    try {
        net::io_context io;
        tcp::resolver resolver(io);
        ws::stream<tcp::socket> socket(io);
        net::connect(socket.next_layer(), resolver.resolve("127.0.0.1", port));
        socket.handshake("127.0.0.1:" + port, "/");
        std::cout << "Connected. Press Ctrl+C to stop.\n";
        for (;;) {
            beast::flat_buffer buffer;
            socket.read(buffer);
            std::cout << beast::buffers_to_string(buffer.data()) << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
