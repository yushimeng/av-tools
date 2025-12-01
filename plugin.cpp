#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>

#pragma pack(push, 1)
struct RtpHeader {
    uint8_t  vpxcc;
    uint8_t  mpt;
    uint16_t seq;
    uint32_t timestamp;
    uint32_t ssrc;
};
#pragma pack(pop)

bool parse_tcp_payload_file(const char* input_file, const char* output_ps)
{
    // ------ 读整个文件 ------
    std::ifstream ifs(input_file, std::ios::binary);
    if (!ifs.is_open()) {
        std::cerr << "Failed to open input file\n";
        return false;
    }

    std::vector<uint8_t> buffer((std::istreambuf_iterator<char>(ifs)),
                                 std::istreambuf_iterator<char>());
    ifs.close();

    size_t size = buffer.size();
    size_t offset = 0;

    // ------ 输出 PS 文件 ------
    std::ofstream ofs(output_ps, std::ios::binary);
    if (!ofs.is_open()) {
        std::cerr << "Failed to open output file\n";
        return false;
    }

    while (offset + 2 <= size)
    {
        // 2 字节大端长度
        uint16_t rtp_len = (buffer[offset] << 8) | buffer[offset + 1];
        offset += 2;

        if (offset + rtp_len > size) {
            std::cerr << "Invalid RTP length, stop.\n";
            break;
        }

        if (rtp_len < 12) {
            std::cerr << "RTP too short.\n";
            break;
        }

        // RTP header 地址
        const uint8_t* rtp_start = buffer.data() + offset;
        const RtpHeader* hdr = reinterpret_cast<const RtpHeader*>(rtp_start);

        // 计算 PS payload
        const uint8_t* payload = rtp_start + 12;
        size_t payload_size = rtp_len - 12;

        // 写入 PS payload
        ofs.write(reinterpret_cast<const char*>(payload), payload_size);

        offset += rtp_len;
    }

    ofs.close();
    return true;
}

int main(int argc, char* argv[])
{
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input_file> <output_ps>\n";
        return -1;
    }

    const char* input_file = argv[1];
    const char* output_ps  = argv[2];

    if (parse_tcp_payload_file(input_file, output_ps)) {
        std::cout << "Parse OK. Use ffplay to play:\n";
        std::cout << "  ffplay -i " << output_ps << "\n";
    } else {
        std::cerr << "Parse failed.\n";
        return -1;
    }
    return 0;
}
