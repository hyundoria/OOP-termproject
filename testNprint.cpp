#include <fstream>
#include <cstdint>
void write_le(uint32_t value, std::ofstream& f) {
    char buf[4] = {
        static_cast<char>(value & 0xFF),
        static_cast<char>((value>>8) & 0xFF),
        static_cast<char>((value>>16) & 0xFF),
        static_cast<char>((value>>24) & 0xFF)
    };
    f.write(buf, 4);
}
int main() {
    std::ofstream fout("testNprint.bin", std::ios::binary);
    // mov r0,10
    write_le((0x01<<26)|(0x01<<24)|(0<<16)|(10<<8)|0x01, fout);
    // print r0
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x01, fout);
    // mov r1,3
    write_le((0x01<<26)|(0x01<<24)|(0<<16)|(3<<8)|0x02, fout);
    // print r1
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x02, fout);
    // add r0, r1
    write_le((0x02<<26)|(0x00<<24)|(0<<16)|(2<<8)|0x01, fout);
    // print r0 // 13
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x01, fout);
    // sub r0, 2
    write_le((0x03<<26)|(0x01<<24)|(0<<16)|(2<<8)|0x01, fout);
    // print r0 // 11
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x01, fout);
    // mul r0, 4   
    write_le((0x04<<26)|(0x01<<24)|(0<<16)|(4<<8)|0x01, fout);
    // print r0 // 44
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x01, fout);
    // push r0
    write_le((0x06<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x01, fout);
    // pop r2
    write_le((0x07<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x03, fout);
    // print r2 // 44
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x03, fout);
    // cmp r2,44    (== 타이밍)
    write_le((0x05<<26)|(0x01<<24)|(0<<16)|(44<<8)|0x03, fout);
    // be 16 (다음 명령 인덱스 기준)
    write_le((0x09<<26)|(0x03<<24)|(0<<16)|(0<<8)|16, fout);
    // mov r1,99 (실행X)
    write_le((0x01<<26)|(0x01<<24)|(0<<16)|(99<<8)|0x02, fout);
    // print r1 (실행X)
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x02, fout);
    // print r2 // 44 (정상 분기)
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x03, fout);
    // cmp r2,40 (다름 타이밍)
    write_le((0x05<<26)|(0x01<<24)|(0<<16)|(40<<8)|0x03, fout);
    // bne 19
    write_le((0x0A<<26)|(0x03<<24)|(0<<16)|(0<<8)|19, fout);
    // mov r2,100 (실행X)
    write_le((0x01<<26)|(0x01<<24)|(0<<16)|(100<<8)|0x03, fout);
    // print r2 (실행X)
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x03, fout);
    // print r2 // 44 (정상 분기)
    write_le((0x0B<<26)|(0x02<<24)|(0<<16)|(0<<8)|0x03, fout);
    fout.close();
}
