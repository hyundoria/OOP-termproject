#include <iostream>
#include <fstream>    // 파일 입출력
#include <string>
#include <cstdint>    // unsigned char, uint32_t
#include <iomanip>    // std::hex, std::setw
#include <vector>     // std::vector
#include <stdexcept>  // std::runtime_error
#include <algorithm>  // for std::reverse if using C++23, or use byte swap intrinsic

uint32_t swap_endian(uint32_t val) {
    uint32_t b0 = (val & 0x000000FF) << 24;
    uint32_t b1 = (val & 0x0000FF00) << 8;
    uint32_t b2 = (val & 0x00FF0000) >> 8;
    uint32_t b3 = (val & 0xFF000000) >> 24;
    return b0 | b1 | b2 | b3;
}

// [ Opcode(6) | Flag(2) | Reserved(8) | Source(8) | Dest(8) ]
const uint32_t OPCODE_SHIFT = 26;
const uint32_t OPCODE_MASK  = 0xFC000000;
const uint32_t FLAG_SHIFT   = 24;
const uint32_t FLAG_MASK    = 0x03000000;
const uint32_t SRC_SHIFT    = 8;
const uint32_t SRC_MASK     = 0x0000FF00;
const uint32_t DEST_MASK    = 0x000000FF;

// 명령어 Opcode
const unsigned char OPCODE_MOV   = 0x01; // 000001
const unsigned char OPCODE_ADD   = 0x02; // 000010
const unsigned char OPCODE_SUB   = 0x03; // 000011
const unsigned char OPCODE_MUL   = 0x04; // 000100
const unsigned char OPCODE_CMP   = 0x05; // 000101
const unsigned char OPCODE_PUSH  = 0x06; // 000110
const unsigned char OPCODE_POP   = 0x07; // 000111
const unsigned char OPCODE_JMP   = 0x08; // 001000
const unsigned char OPCODE_BE    = 0x09; // 001001
const unsigned char OPCODE_BNE   = 0x0A; // 001010
const unsigned char OPCODE_PRINT = 0x0B; // 001011

// 레지스터 ID
const unsigned char R0 = 0x01;
const unsigned char R1 = 0x02;
const unsigned char R2 = 0x03;
const unsigned char PC = 0x04;
const unsigned char SP = 0x05;
const unsigned char BP = 0x06;
const unsigned char ZF = 0x07;
const unsigned char CF = 0x08;
const unsigned char OF = 0x09;

class VMContext;

// 1. Instruction (명령어) 인터페이스 (추상 기본 클래스)

class Instruction {
    public:
        unsigned char src;
        unsigned char dest;
        unsigned char flag;

        // 생성자: 파싱된 정보를 저장
        Instruction(unsigned char s, unsigned char d, unsigned char f) : src(s), dest(d), flag(f) {}

        virtual void execute(VMContext& c) = 0;

        virtual ~Instruction() {}
    };

// 2. VMContext (가상 머신 상태) 클래스
class VMContext {
public:

unsigned char r0, r1, r2, pc, sp, bp, zf, cf, of;
    
    std::vector<unsigned char> stack;
    
    std::vector<Instruction*> code;

    // 생성자
    VMContext() : r0(0), r1(0), r2(0), pc(0), zf(0), cf(0), of(0), stack(256)
    {
        // 스택 포인터(sp)는 스택의 맨 끝을 가리키도록 초기화 (스택은 높은 주소 -> 낮은 주소)
        sp = 255; 
        bp = 255;
    }

    // 소멸자 (메모리 해제)
    ~VMContext() {
        for (Instruction* inst : code) {
            delete inst;
        }
    }

    // 헬퍼: 레지스터 ID로 값 읽기
    unsigned char getRegisterValue(unsigned char reg) {

        switch (reg) {
            case R0: return r0;
            case R1: return r1;
            case R2: return r2;
            case PC: return pc;
            case SP: return sp;
            case BP: return bp;
            case ZF: return zf;
            case CF: return cf;
            case OF: return of;
        }
        return 0;
    }

    void setRegisterValue(uint8_t regID, uint8_t value) {
        switch (regID) {
            case R0: r0 = value; break;
            case R1: r1 = value; break;
            case R2: r2 = value; break;
            case PC: pc = value; break;
            case SP: sp = value; break;
            case BP: bp = value; break;
            case ZF: zf = value; break;
            case CF: cf = value; break;
            case OF: of = value; break;
            default:
                std::cerr << "오류: 알 수 없는 레지스터 ID " << (int)regID << std::endl;
        }
    }


    // 헬퍼: 피연산자가 레지스터인지 값(Value)인지 Flag에 따라 반환 [cite: 57-62]
    unsigned char getValue(unsigned char operand, unsigned char flagType) {
        // flagType 0 = Register, 1 = Value
        if (flagType == 0) { // 레지스터
            return getRegisterValue(operand);
        } else { // 값(Value)
            return operand;
        }
    }

    Instruction* parseInstruction(uint32_t command);
    void loadCode(const std::string& filename);
    void runCode();

};

// 3. 실제 명령어 구현 (Command Pattern의 ConcreteCommand)
// --- opPRINT ---
class opPRINT : public Instruction {
public:
    // 부모 생성자 호출
    opPRINT(unsigned char s, unsigned char d, unsigned char f) : Instruction(s, d, f) {}

    // PRINT 명령어의 실제 동작 [cite: 123]
    virtual void execute(VMContext& c) override {
        // 명세서: PRINT [REG|VAL] [cite: 42]
        // Flag 10: 단일 Register [cite: 60]
        // Flag 11: 단일 Value [cite: 61]
        
        unsigned char valueToPrint = 0;

        if (flag == 0b10) { // 2 (단일 Register)
            // 단일 Operand는 Dest 필드를 사용하는 것으로 가정 (명세서에 불명확)
            valueToPrint = c.getRegisterValue(dest); 
        } else if (flag == 0b11) { // 3 (단일 Value)
            valueToPrint = dest; // 값 자체
        } else {
             std::cerr << "PRINT 오류: 잘못된 Flag " << (int)flag << std::endl;
        }

        // C++은 unsigned char를 숫자가 아닌 '문자'로 출력하려 하므로 (int)로 캐스팅
        std::cout << (int)valueToPrint << std::endl;

        // 중요: PC를 1 증가시켜 다음 명령어를 가리키게 함
        c.pc++;
    }
};


    // 32비트 명령어를 파싱하여 Instruction 객체를 생성하는 함수
    Instruction* VMContext::parseInstruction(uint32_t command) {
        // 비트 연산으로 각 부분 추출 
        unsigned char opcode = (command & OPCODE_MASK) >> OPCODE_SHIFT;
        unsigned char flag   = (command & FLAG_MASK)   >> FLAG_SHIFT;
        unsigned char src    = (command & SRC_MASK)    >> SRC_SHIFT;
        unsigned char dest   = (command & DEST_MASK);


        // Opcode에 따라 적절한 명령어 객체 생성 (Command Pattern)
        switch (opcode) {
            // case OPCODE_MOV:
            //     return new opMOV(src, dest, flag);
            // case OPCODE_ADD:
            //     return new opADD(src, dest, flag);
            
            case OPCODE_PRINT: // 0x0B (PRINT)
                // opPRINT는 src, dest가 필요 없지만, 파싱은 동일하게 함
                // flag에 따라 src/dest 중 뭘 쓸지 opPRINT::execute에서 결정
                return new opPRINT(src, dest, flag); 
            
            // ... (다른 명령어들) ...

            default:
                std::cerr << "경고: 알 수 없는 Opcode " << std::hex << (int)opcode << std::endl;
                return nullptr; // 알 수 없는 명령어는 무시
        }
    }

    // .bin 파일 로드 [cite: 97]
    void VMContext::loadCode(const std::string& filename) {
        // 1. 파일을 바이너리 읽기 모드로 엽니다.
        std::ifstream file(filename, std::ios::binary | std::ios::in);

        if (!file.is_open()) {
            throw std::runtime_error("오류: " + filename + " 파일을 열 수 없습니다.");
        }

        uint32_t command;
        // 2. 파일 끝까지 4바이트(32비트)씩 읽습니다.
        while (file.read(reinterpret_cast<char*>(&command), sizeof(command))) {
            // 3. 32비트 명령어를 파싱하여 객체로 만듭니다.

            command = swap_endian(command);
            Instruction* inst = parseInstruction(command);
            if (inst) {
                // 4. 파싱된 명령어 객체를 'code' 벡터에 저장합니다.
                code.push_back(inst);
            }
            else {
                throw std::runtime_error("알 수 없는 Opcode");
            }
        }

        file.close();
    }

     // 코드 실행 (CPU 루프) [cite: 98]
    void VMContext::runCode() {
        // pc(Program Counter)가 코드의 끝에 도달할 때까지 반복
        while (pc < code.size()) {
            // 1. 현재 pc가 가리키는 명령어 객체를 가져옴
            Instruction* currentInstruction = code[pc];

            // 2. 명령어 실행 (다형성에 의해 알맞은 execute가 호출됨)
            currentInstruction->execute(*this); // 'this'는 VMContext 객체 자신
        }
    }

int main(int argc, char* argv[]) {

    // 1. 파일 이름 입력 확인 (순서도 참고 [cite: 16, 21, 22])
    if (argc < 2) {
        std::cerr << "오류: 파일이 입력되지 않았음" << std::endl;
        std::cerr << "사용법: " << argv[0] << " <filename.bin>" << std::endl;
        return 1;
    }
    std::string filename = argv[1];

    try {
        // 2. 가상 머신 생성
        VMContext myVM;

        // 3. 코드 로드 (파일 읽기 및 명령어 파싱)
        myVM.loadCode(filename);

        // 4. 코드 실행 (CPU 루프 시작) [cite: 18]
        myVM.runCode();

    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0; // 종료 [cite: 20]
}