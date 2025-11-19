#include <iostream>
#include <fstream> // 파일 입출력
#include <string>
#include <cstdint>   // unsigned char, uint32_t
#include <iomanip>   // std::hex, std::setw
#include <vector>    // std::vector
#include <stdexcept> // std::runtime_error
#include <algorithm> // for std::reverse if using C++23, or use byte swap intrinsic
#include <bitset> // 오류나서 추가했습니다.
uint32_t swap_endian(uint32_t val)
{
    uint32_t b0 = (val & 0x000000FF) << 24;
    uint32_t b1 = (val & 0x0000FF00) << 8;
    uint32_t b2 = (val & 0x00FF0000) >> 8;
    uint32_t b3 = (val & 0xFF000000) >> 24;
    return b0 | b1 | b2 | b3;
}

// [ Opcode(6) | Flag(2) | Reserved(8) | Source(8) | Dest(8) ]
const uint32_t OPCODE_SHIFT = 26;
const uint32_t OPCODE_MASK = 0xFC000000;
const uint32_t FLAG_SHIFT = 24;
const uint32_t FLAG_MASK = 0x03000000;
// reserved에 대한 부분이 없어 추가했습니다. - 장윤상
const uint32_t RESERVED_SHIFT = 16;
const uint32_t RESERVED_MASK = 0x00FF0000;
const uint32_t SRC_SHIFT = 8;
const uint32_t SRC_MASK = 0x0000FF00;
const uint32_t DEST_MASK = 0x000000FF;

// 명령어 Opcode
const unsigned char OPCODE_MOV = 0x01;   // 000001
const unsigned char OPCODE_ADD = 0x02;   // 000010
const unsigned char OPCODE_SUB = 0x03;   // 000011
const unsigned char OPCODE_MUL = 0x04;   // 000100
const unsigned char OPCODE_CMP = 0x05;   // 000101
const unsigned char OPCODE_PUSH = 0x06;  // 000110
const unsigned char OPCODE_POP = 0x07;   // 000111
const unsigned char OPCODE_JMP = 0x08;   // 001000
const unsigned char OPCODE_BE = 0x09;    // 001001
const unsigned char OPCODE_BNE = 0x0A;   // 001010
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

class Instruction
{
public:
    unsigned char src;
    unsigned char dest;
    unsigned char flag;
    unsigned char res;

    // 생성자: 파싱된 정보를 저장
    Instruction(unsigned char s, unsigned char d, unsigned char f, unsigned char r ) : src(s), dest(d), flag(f), res(r) {}

    virtual void execute(VMContext &c) = 0;

    virtual ~Instruction() {}
};

class VMContext
{
public:
    unsigned char r0, r1, r2, pc, sp, bp, zf, cf, of;

    std::vector<unsigned char> stack;

    std::vector<Instruction *> code;

    // 생성자
    VMContext() : r0(0), r1(0), r2(0), pc(0), zf(0), cf(0), of(0), stack(256)
    {
        // 스택 포인터(sp)는 스택의 맨 끝을 가리키도록 초기화 (스택은 높은 주소 -> 낮은 주소)
        sp = 255;
        bp = 255;
    }

    // 소멸자 (메모리 해제)
    ~VMContext()
    {
        for (Instruction *inst : code)
        {
            delete inst;
        }
    }

    // 레지스터 ID로 값 읽기
    unsigned char getRegisterValue(unsigned char reg)
    {

        switch (reg)
        {
        case R0:
            return r0;
        case R1:
            return r1;
        case R2:
            return r2;
        case PC:
            return pc;
        case SP:
            return sp;
        case BP:
            return bp;
        case ZF:
            return zf;
        case CF:
            return cf;
        case OF:
            return of;
        }
        return 0;
    }

    // 레지스터 값 설정
    void setRegisterValue(uint8_t regID, uint8_t value)
    {
        switch (regID)
        {
        case R0:
            r0 = value;
            break;
        case R1:
            r1 = value;
            break;
        case R2:
            r2 = value;
            break;
        case PC:
            pc = value;
            break;
        case SP:
            sp = value;
            break;
        case BP:
            bp = value;
            break;
        case ZF:
            zf = value;
            break;
        case CF:
            cf = value;
            break;
        case OF:
            of = value;
            break;
        default:
            std::cerr << "오류: 알 수 없는 레지스터 ID " << (int)regID << std::endl;
        }
    }

    // 피연산자가 레지스터인지 값(Value)인지 Flag에 따라 반환
    unsigned char getValue(unsigned char operand, unsigned char flagType)
    {
        // flagType 0 = Register, 1 = Value
        if (flagType == 0)
        { // 레지스터
            return getRegisterValue(operand);
        }
        else
        { // 값(Value)
            return operand;
        }
    }

    void push(unsigned char value)
    {
        // 0번지까지 꽉 찼다면 오버플로우
        if (sp == 0)
        {
            std::cerr << "스택 오버플로우!\n";
            return;
        }

        stack[sp] = value; 
        sp--;              
        
        // [DEBUG]
        // std::cout << "[DEBUG] PUSH " << (int)value << " at " << (int)(sp+1) << "\n";
    }

    unsigned char pop()
    {
        // sp가 255라면 스택이 비어있는 상태 (초기 상태로 돌아옴)
        if (sp == 255)
        {
            std::cerr << "스택 언더플로우!\n";
            return 0;
        }

        sp++;             
        return stack[sp];  
    }

    void setFlagADD(unsigned char a, unsigned char b, int result) // cf 판단 위해 int 타입으로 flag 결정
    {
        zf = of = cf = 0; // 플래그 초기화

        zf = ((unsigned char)result == 0);             
        cf = (result > 255);    // int타입 result가 256 이상이면 cf = 1 (cf 는 unsigned 연산에서 carry flag)
        int8_t signedA = a;
        int8_t signedB = b;
        int8_t signedResult = result;
        of = ((signedA >= 0 && signedB >= 0 && signedResult < 0) || // 덧셈에서의 오버플로우 발생 조건
            (signedA < 0 && signedB < 0 && signedResult >= 0)); // 조건 만족시 of = 1
    }

    void setFlagSUB(unsigned char a, unsigned char b, int result) // cf 판단 위해 int 타입으로 flag 결정
    {
        zf = of = cf = 0; // 플래그 초기화

        zf = ((unsigned char)result == 0);
        cf = (a < b);         // 이 경우 result가 음수가 나오는데 unsigned로 저장해야하므로 cf = 1로 설정
        int8_t signedA = a;
        int8_t signedB = b;
        int8_t signedResult = result;
        of = ((signedA >= 0 && signedB < 0 && signedResult < 0) || // 뺄셈에서의 오버플로우 발생 조건
            (signedA < 0 && signedB >= 0 && signedResult >= 0)); // 조건 만족시 of = 1
    }                                                     

    void setFlagMUL(unsigned char a, unsigned char b, int result) // cf 판단 위해 int 타입으로 flag 결정
    {
        zf = of = cf = 0; // 플래그 초기화

        zf = ((unsigned char)result == 0);
        cf = (result > 255);   // result가 255보다 크면 8비트보다 상위 비트는 잘리므로 cf = 1
        of = (cf == 1);        // 곱셈에서 오버플로우는 of는 cf와 동일조건 8비트를 넘어서면 of = 1
    }                          

    void setFlagCMP(unsigned char a, unsigned char b, int result)
    {
        zf = of = cf = 0; // 플래그 초기화

        if (result == 0) zf = 1;
        else if (result > 0) cf = 1;
        else of = 1;
    }

    Instruction *parseInstruction(uint32_t command);
    void loadCode(const std::string &filename);
    void runCode();
};

// 실제 명령어 구현
class opPRINT : public Instruction
{
public:
    // 부모 생성자 호출
    opPRINT(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}

    virtual void execute(VMContext &c) override
    {

        unsigned char valueToPrint = 0;

        if (flag == 0b10)
        { // 2 (단일 Register)
            valueToPrint = c.getRegisterValue(dest);
        }
        else if (flag == 0b11)
        {                        // 3 (단일 Value)
            valueToPrint = dest; // 값 자체
        }
        else
        {
            std::cerr << "PRINT 오류: 잘못된 Flag " << (int)flag << std::endl;
        }

        // C++은 unsigned char를 숫자가 아닌 '문자'로 출력하려 하므로 (int)로 캐스팅
        // 25.11.16 이윤석 - 결과값이 16진수로 출력돼서 10진수로 출력되도록 수정
        std::cout << std::dec << (int)valueToPrint << std::endl;

        // PC를 1 증가시켜 다음 명령어
        c.pc++;
    }
};

/*
25.11.18 - 장윤상

! 만약 뭔가를 수정해도 결과가 반영되지 않는다면 컴파일이 안된것으로 터미널에 아래 명령어를 입력하시고 다시 해보시길 바랍니다
  g++ -std=c++17 termp.cpp -o termp

! sp값 255로 수정하여 pop push에 약간의 변화 있습니다. 테스트케이스는 잘 돌아갑니다.
*/

class opMOV : public Instruction
{
public:
    opMOV(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}

    virtual void execute(VMContext &c) override
    {

        switch (flag)
        {
        case 0b00:
        { // Src=Register, Dest=Register
            unsigned char srcVal = c.getRegisterValue(src);
            c.setRegisterValue(dest, srcVal);
            break;
        }

        case 0b01:
        { // Dest=Register, Src=Immediate
            c.setRegisterValue(dest, src);
            break;
        }

        case 0b10: // 단일 Register (dest만 의미)

        case 0b11: // 단일 Immediate
            std::cerr << "MOV 오류: 단일 오퍼랜드 모드는 지원 안 함." << std::endl;
            break;

        default:
            std::cerr << "MOV 오류: 잘못된 flag " << (int)flag << std::endl;
        }

        // 다음 명령어로 이동
        c.pc++;
    }
};

class opADD : public Instruction
{
public:
    opADD(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}

    virtual void execute(VMContext &c) override
    {

        int result = 0; // cf, of 설정하기 위해 int 타입으로 변경

        switch (flag) 
        {
        case 0b00:
        { // Register + Register
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = c.getRegisterValue(src);
            result = a + b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagADD(a, b, result);
            break;
        }

        case 0b01:
        { // Register + Immediate
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = src;
            result = a + b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagADD(a, b, result);
            break;
        }

        case 0b10:
        { // 단일 Register
            unsigned char a = c.getRegisterValue(dest);
            result = a + a;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagADD(a, a, result);
            break;
        }

        case 0b11:
        { // 단일 Immediate
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = dest; // 단일 Immediate는 dest 저장 방식
            result = a + b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagADD(a, b, result);
            break;
        }
        }

        // 플래그는 필요하면 여기서 설정 가능(ZF, CF 등)
        c.pc++;
    }
};

class opPUSH : public Instruction
{
public:
    opPUSH(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {}

    virtual void execute(VMContext &c) override
    {

        unsigned char value = 0;

        if (flag == 0b10)
        { // 2: 단일 Register (예: PUSH R0)
            // dest 필드에서 *레지스터 ID*를 읽음
            value = c.getRegisterValue(dest);
        }
        else if (flag == 0b11)
        { // 3: 단일 Value (예: PUSH 5)
            // dest 필드에서 *값 자체*를 읽음
            value = dest; // <--- 'src'가 아니라 'dest' 였습니다.
        }
        else
        {
            std::cerr << "PUSH 오류: 잘못된 flag " << (int)flag << ". (기대값: 2 또는 3)\n";
            c.pc++;
            return;
        }

        // [DEBUG] PUSH value=... 로그를 여기서 찍으면 정확합니다.
        // std::cout << "[DEBUG] PUSH value=" << (int)value << " -> ...\n";

        c.push(value); // 'stack' 배열에 value를 저장
        c.pc++;
    }
};

class opPOP : public Instruction
{
public:
    opPOP(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {}

    virtual void execute(VMContext &c) override
    {

        if (flag != 0b10)
        { // <--- ✅ 수정: '단일 Register' 플래그(2)인지 확인
            std::cerr << "POP 오류: 잘못된 flag " << (int)flag << ". (기대값: 2)\n";
            c.pc++;
            return;
        }

        unsigned char value = c.pop();    // 스택 top 꺼냄
        c.setRegisterValue(dest, value); // 'dest' 레지스터에 저장

        c.pc++;
    }
};

// 25.11.16 이윤석 - SUB, MUL, CMP, BE 추가
class opSUB : public Instruction
{
public:
    opSUB(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}

    virtual void execute(VMContext &c) override
    {
        int result = 0;

        switch (flag)
        {
        case 0b00:
        { // Register - Register
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = c.getRegisterValue(src);
            result = a - b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagSUB(a, b, result);
            break;
        }

        case 0b01:
        { // Register - Immediate
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = src;
            result = a - b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagSUB(a, b, result);
            break;
        }

        case 0b10:
        { // 단일 Register
            unsigned char a = c.getRegisterValue(dest);
            result = a - a;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagSUB(a, a, result);
            break;
        }

        case 0b11:
        { // 단일 Immediate
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = dest; // 단일 Immediate는 dest 저장 방식
            result = a - b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagSUB(a, b, result);
            break;
        }
        }

        c.pc++;
    }
};

class opMUL : public Instruction
{
public:
    opMUL(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}
    virtual void execute(VMContext &c) override
    {
        int result = 0;

        switch (flag)
        {
        case 0b00:
        { // Register * Register
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = c.getRegisterValue(src);
            result = a * b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagMUL(a, b, result);
            break;
        }

        case 0b01:
        { // Register * Immediate
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = src;
            result = a * b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagMUL(a, b, result);
            break;
        }

        case 0b10:
        { // 단일 Register
            unsigned char a = c.getRegisterValue(dest);
            result = a * a;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagMUL(a, a, result);
            break;
        }

        case 0b11:
        { // 단일 Immediate
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = dest; // 단일 Immediate는 dest 저장 방식
            result = a * b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagMUL(a, b, result);
            break;
        }
        }
        
        c.pc++;
    }
};

class opCMP : public Instruction
{
public:
    opCMP(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}
    virtual void execute(VMContext &c) override
    {
        // Read left operand (dest) - must be a register
        unsigned char left = c.getRegisterValue(dest);

        // Read right operand (src) - determine using flag
        unsigned char right = 0;
        if (flag == 0b00)
        {
            right = c.getRegisterValue(src);
        }
        else if (flag == 0b01)
        {
            right = src;
        }
        else
        {
            if (flag == 0b10) // single register
            {
                right = 0; // compare dest with 0
            }
            else // 0b11 single value
            {
                right = dest;
                left = 0;
            }
        }
        int result = (int)left - (int)right;
        c.setFlagCMP(left, right, result);
       
        c.pc++;
    }
};

class opBE : public Instruction
{
public:
    opBE(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}
    virtual void execute(VMContext &c) override
    {
        unsigned char target = 0;
        if (flag == 0b10)
        {
            // single register operand
            target = c.getRegisterValue(dest);
        }
        else if (flag == 0b11)
        {
            // single immediate operand
            target = dest;
        }
        else
        {
            std::cerr << "BE warning: unexpected flag " << std::bitset<2>(flag) << " - treating dest as immediate\n";
            target = dest;
        }

        if (c.zf == 1)
        {
            c.pc = target;
        }
        else
        {
            c.pc++;
        }
    }
};

class opBNE : public Instruction
{
public:
    opBNE(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}
    virtual void execute(VMContext &c) override
    {
        unsigned char target = 0;
        if (flag == 0b10)
        {
            target = c.getRegisterValue(dest);
        }
        else if (flag == 0b11)
        {
            target = dest;
        }
        else
        {
            std::cerr << "BNE warning: unexpected flag " << std::bitset<2>(flag) << " - treating dest as immediate\n";
            target = dest;
        }

        if (c.zf == 0)
        {
            c.pc = target;
        }
        else
        {
            c.pc++;
        }
    }
};

class opJMP : public Instruction
{
public:
    opJMP(unsigned char s, unsigned char d, unsigned char f, unsigned char r) : Instruction(s, d, f, r) {}
    virtual void execute(VMContext& c) override
    {
        unsigned char target = 0;
        if (flag == 0b10)
        {
            target = c.getRegisterValue(dest);
        }
        else if (flag == 0b11)
        {
            target = dest;
        }
        else
        {
            std::cerr << "JMP warning: unexpected flag " << std::bitset<2>(flag) << " - treating dest as immediate\n";
            target = dest; // flag가 잘못되더라도 경고후 dest를 target으로 pc 변경
        }

        c.pc = target;
    }
};

// 25.11.16 이윤석 - opcode를 6비트, flag를 2비트로 출력하도록 수정 + opName 함수 추가
const char *opName(unsigned char op)
{
    if (op == OPCODE_MOV)
        return "MOV";
    if (op == OPCODE_ADD)
        return "ADD";
    if (op == OPCODE_SUB)
        return "SUB";
    if (op == OPCODE_MUL)
        return "MUL";
    if (op == OPCODE_CMP)
        return "CMP";
    if (op == OPCODE_PUSH)
        return "PUSH";
    if (op == OPCODE_POP)
        return "POP";
    if (op == OPCODE_JMP)
        return "JMP";
    if (op == OPCODE_BE)
        return "BE";
    if (op == OPCODE_BNE)
        return "BNE";
    if (op == OPCODE_PRINT)
        return "PRINT";
    return "UNKNOWN";
}

// 32비트 명령어를 파싱하여 Instruction 객체를 생성하는 함수
Instruction *VMContext::parseInstruction(uint32_t command)
{
    // 비트 연산으로 각 부분 추출
    unsigned char opcode = (command & OPCODE_MASK) >> OPCODE_SHIFT;
    unsigned char flag = (command & FLAG_MASK) >> FLAG_SHIFT;
    unsigned char res = (command & RESERVED_MASK) >> RESERVED_SHIFT;
    unsigned char src = (command & SRC_MASK) >> SRC_SHIFT;
    unsigned char dest = (command & DEST_MASK);

    std::cout << "CMD HEX: " << std::hex << command
              << " OPCODE=" << std::bitset<6>(opcode)
              << " [" << opName(opcode) << "]"
              << " FLAG=" << std::bitset<2>(flag)
              << " RSV=" << (int)res
              << " SRC=" << (int)src
              << " DEST=" << (int)dest << std::endl;

    // Opcode에 따라 적절한 명령어 객체 생성
    switch (opcode)
    {

    case OPCODE_PRINT: // 0x0B (PRINT)
        return new opPRINT(src, dest, flag, res);

    // ... (다른 명령어들) ...

    // 25.11.14(금) - 장윤상, OPCODE_ADD 추가
    case OPCODE_MOV:
        return new opMOV(src, dest, flag, res);

    case OPCODE_ADD:
        return new opADD(src, dest, flag, res);

    case OPCODE_POP:
        return new opPOP(src, dest, flag, res);

    case OPCODE_PUSH:
        return new opPUSH(src, dest, flag, res);

    // 25.11.16(일) - 이윤석 SUB, MUL, CMP, BE, BNE 추가
    case OPCODE_SUB:
        return new opSUB(src, dest, flag, res);
    case OPCODE_MUL:
        return new opMUL(src, dest, flag, res);
    case OPCODE_CMP:
        return new opCMP(src, dest, flag, res);
    case OPCODE_BE:
        return new opBE(src, dest, flag, res);
    case OPCODE_BNE:
        return new opBNE(src, dest, flag, res);

    case OPCODE_JMP:
        return new opJMP(src, dest, flag, res);

    default:
        std::cerr << "경고: 알 수 없는 Opcode " << std::hex << (int)opcode << std::endl;
        return nullptr; // 알 수 없는 명령어는 무시
    }
}

// .bin 파일 로드
void VMContext::loadCode(const std::string &filename)
{
    // 파일을 바이너리 읽기 모드로
    std::ifstream file(filename, std::ios::binary | std::ios::in);

    if (!file.is_open())
    {
        throw std::runtime_error("오류: " + filename + " 파일을 열 수 없습니다.");
    }

    uint32_t command;
    // 파일 끝까지 4바이트(32비트)씩 읽는다.
    while (file.read(reinterpret_cast<char *>(&command), sizeof(command)))
    {

        // 빅엔디안으로 변환 후 32비트 명령어를 파싱하여 객체로 만듭니다.
        command = swap_endian(command);
        Instruction *inst = parseInstruction(command);
        if (inst)
        {
            // 4. 파싱된 명령어 객체를 'code' 벡터에 저장합니다.
            code.push_back(inst);
        }
        else
        {
            throw std::runtime_error("알 수 없는 Opcode");
        }
    }

    file.close();
}

// 코드 실행
void VMContext::runCode()
{
    // pc(Program Counter)가 코드의 끝에 도달할 때까지 반복
    while (pc < code.size())
    {
        // 1. 현재 pc가 가리키는 명령어 객체를 가져옴
        Instruction *currentInstruction = code[pc];

        // 2. 명령어 실행 (다형성에 의해 알맞은 execute가 호출됨)
        currentInstruction->execute(*this); // 'this'는 VMContext 객체 자신
    }
}

int main(int argc, char *argv[])
{

    // 1. 파일 이름 입력 확인
    if (argc < 2)
    {
        std::cerr << "오류: 파일이 입력되지 않았음" << std::endl;
        std::cerr << "사용법: " << argv[0] << " <filename.bin>" << std::endl;
        return 1;
    }
    std::string filename = argv[1];

    try
    {
        // 2. 가상 머신 생성
        VMContext myVM;

        // 3. 코드 로드 (파일 읽기 및 명령어 파싱)
        myVM.loadCode(filename);

        // 4. 코드 실행
        myVM.runCode();
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0;
}