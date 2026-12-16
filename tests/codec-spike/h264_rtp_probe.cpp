#include <rtc/h264rtpdepacketizer.hpp>
#include <rtc/h264rtppacketizer.hpp>

#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

int main(int argc, char **argv) {
    if (argc != 3) {
        std::cerr << "Usage: h264-rtp-probe <annex-b input> <output>\n";
        return 2;
    }
    try {
        std::ifstream input(argv[1], std::ios::binary);
        if (!input)
            throw std::runtime_error("Cannot open input");
        std::vector<char> bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        if (bytes.empty())
            throw std::runtime_error("Empty input");

        auto config = std::make_shared<rtc::RtpPacketizationConfig>(1234, "spike", 96, 90000);
        rtc::H264RtpPacketizer packetizer(rtc::NalUnit::Separator::StartSequence, config, 500);
        rtc::H264RtpDepacketizer depacketizer(rtc::NalUnit::Separator::StartSequence);
        const auto *begin = reinterpret_cast<const std::byte *>(bytes.data());
        rtc::message_vector messages{rtc::make_message(begin, begin + bytes.size())};
        packetizer.outgoing(messages, {});
        const auto packets = messages.size();
        if (packets < 2)
            throw std::runtime_error("Expected multiple RTP packets");
        depacketizer.incomingChain(messages, {});
        if (messages.size() != 1 || messages.front()->empty())
            throw std::runtime_error("Failed to reconstruct H.264 stream");
        std::ofstream output(argv[2], std::ios::binary);
        output.write(reinterpret_cast<const char *>(messages.front()->data()),
                     static_cast<std::streamsize>(messages.front()->size()));
        if (!output)
            throw std::runtime_error("Cannot write output");
        std::cout << "RTP packets: " << packets << '\n';
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
