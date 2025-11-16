#include <fstream>
#include <cstdint>
uint32_t swap_endian(uint32_t val)
{
    uint32_t b0 = (val & 0x000000FF) << 24;
    uint32_t b1 = (val & 0x0000FF00) << 8;
    uint32_t b2 = (val & 0x00FF0000) >> 8;
    uint32_t b3 = (val & 0xFF000000) >> 24;
    return b0 | b1 | b2 | b3;
}
void write_swapped(uint32_t value, std::ofstream &f)
{
    uint32_t swapped = swap_endian(value);
    f.write(reinterpret_cast<char *>(&swapped), 4);
}
int main()
{
    std::ofstream fout("testNprint.bin", std::ios::binary);
    // mov r0,10
    write_swapped((0x01 << 26) | (0x01 << 24) | (0 << 16) | (10 << 8) | 0x01, fout);
    // print r0
    write_swapped((0x0B << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x01, fout);
    // mov r1,3
    write_swapped((0x01 << 26) | (0x01 << 24) | (0 << 16) | (3 << 8) | 0x02, fout);
    // print r1
    write_swapped((0x0B << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x02, fout);
    // add r0, r1
    write_swapped((0x02 << 26) | (0x00 << 24) | (0 << 16) | (2 << 8) | 0x01, fout);
    // print r0
    write_swapped((0x0B << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x01, fout);
    // sub r0, 2
    write_swapped((0x03 << 26) | (0x01 << 24) | (0 << 16) | (2 << 8) | 0x01, fout);
    // print r0
    write_swapped((0x0B << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x01, fout);
    // mul r0, 4
    write_swapped((0x04 << 26) | (0x01 << 24) | (0 << 16) | (4 << 8) | 0x01, fout);
    // print r0
    write_swapped((0x0B << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x01, fout);
    // push r0
    write_swapped((0x06 << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x01, fout);
    // pop r2
    write_swapped((0x07 << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x03, fout);
    // print r2
    write_swapped((0x0B << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x03, fout);
    // cmp r2,44
    write_swapped((0x05 << 26) | (0x01 << 24) | (0 << 16) | (44 << 8) | 0x03, fout);
    // be 13 (CMP 결과에 따라 분기)
    write_swapped((0x09 << 26) | (0x03 << 24) | (0 << 16) | (0 << 8) | 16, fout);
    // print 0 (ZF==0일 때 동작)
    write_swapped((0x0B << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x00, fout);
    // print 1 (ZF==1일 때 동작)
    write_swapped((0x0B << 26) | (0x02 << 24) | (0 << 16) | (0 << 8) | 0x01, fout);

    fout.close();
}
