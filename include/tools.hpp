#include <sstream>
#include <cstdint>
#include <vector>
template <typename intTyp>
struct por 
{
    intTyp payload;
    intTyp options;
    intTyp route;
};

void write_u32_be(std::vector<uint8_t>& packet,
                  size_t offset,
                  uint32_t value)
{
    packet[offset]     = (value >> 24) & 0xFF;
    packet[offset + 1] = (value >> 16) & 0xFF;
    packet[offset + 2] = (value >> 8) & 0xFF;
    packet[offset + 3] = value & 0xFF;
}
uint32_t read_u32_be(const std::vector<uint8_t>& data, size_t pos)
{
    return (static_cast<uint32_t>(data.at(pos)) << 24) |
           (static_cast<uint32_t>(data.at(pos + 1)) << 16) |
           (static_cast<uint32_t>(data.at(pos + 2)) << 8) |
           (static_cast<uint32_t>(data.at(pos + 3)));
}
void print_bytes(std::vector<uint8_t>& packet_)
{
    for (uint8_t byte : packet_) {
        std::cout << std::hex
                  << std::uppercase
                  << std::setw(2)
                  << std::setfill('0')
                  << static_cast<int>(byte) << ' ';
    }
}

template<typename T>
std::string vector_to_string(const std::vector<T>& vec)
{
    std::ostringstream oss;

    for (size_t i = 0; i < vec.size(); ++i)
    {
        if (i > 0)
            oss << ' ';

        oss << vec[i];
    }

    return oss.str();
}
