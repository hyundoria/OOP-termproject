#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <iomanip>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <bitset>
#include <exception>

uint32_t swap_endian(uint32_t val)
{
    uint32_t b0 = (val & 0x000000FF) << 24;
    uint32_t b1 = (val & 0x0000FF00) << 8;
    uint32_t b2 = (val & 0x00FF0000) >> 8;
    uint32_t b3 = (val & 0xFF000000) >> 24;
    return b0 | b1 | b2 | b3;
}

const uint32_t OPCODE_SHIFT = 26;
const uint32_t OPCODE_MASK = 0xFC000000;
const uint32_t FLAG_SHIFT = 24;
const uint32_t FLAG_MASK = 0x03000000;
const uint32_t RESERVED_SHIFT = 16;
const uint32_t RESERVED_MASK = 0x00FF0000;

const uint32_t SRC_SHIFT = 8;
const uint32_t SRC_MASK = 0x0000FF00;
const uint32_t DEST_MASK = 0x000000FF;

const unsigned char OPCODE_MOV = 0x01;
const unsigned char OPCODE_ADD = 0x02;
const unsigned char OPCODE_SUB = 0x03;
const unsigned char OPCODE_MUL = 0x04;
const unsigned char OPCODE_CMP = 0x05;
const unsigned char OPCODE_PUSH = 0x06;
const unsigned char OPCODE_POP = 0x07;
const unsigned char OPCODE_JMP = 0x08;
const unsigned char OPCODE_BE = 0x09;
const unsigned char OPCODE_BNE = 0x0A;
const unsigned char OPCODE_PRINT = 0x0B;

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

    Instruction(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : src(s), dest(d), flag(f), res(r) {
    }

    virtual void execute(VMContext& c) = 0;
    virtual ~Instruction() {}
};

class VMContext
{
public:
    unsigned char r0, r1, r2, pc, sp, bp, zf, cf, of;
    std::vector<unsigned char> stack;
    std::vector<Instruction*> code;

    VMContext() : r0(0), r1(0), r2(0), pc(0), zf(0), cf(0), of(0), stack(256)
    {
        sp = 255;
        bp = 255;
    }

    ~VMContext()
    {
        for (Instruction* inst : code)
        {
            delete inst;
        }
    }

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

    unsigned char getValue(unsigned char operand, unsigned char flagType)
    {
        if (flagType == 0)
        {
            return getRegisterValue(operand);
        }
        else
        {
            return operand;
        }
    }

    void push(unsigned char value)
    {
        if (sp == 0)
        {
            throw std::runtime_error("스택 오버플로우");
        }
        stack[sp] = value;
        sp--;
    }

    unsigned char pop()
    {
        if (sp == 255)
        {
            throw std::runtime_error("스택 언더플로우");
        }

        sp++;
        return stack[sp];
    }

    void setFlagADD(unsigned char a, unsigned char b, int result)
    {
        zf = of = cf = 0;
        zf = ((unsigned char)result == 0);
        cf = (result > 255);
        int8_t signedA = a;
        int8_t signedB = b;
        int8_t signedResult = result;
        of = ((signedA >= 0 && signedB >= 0 && signedResult < 0) ||
            (signedA < 0 && signedB < 0 && signedResult >= 0));
    }

    void setFlagSUB(unsigned char a, unsigned char b, int result)
    {
        zf = of = cf = 0;
        zf = ((unsigned char)result == 0);
        cf = (a < b);
        int8_t signedA = a;
        int8_t signedB = b;
        int8_t signedResult = result;
        of = ((signedA >= 0 && signedB < 0 && signedResult < 0) ||
            (signedA < 0 && signedB >= 0 && signedResult >= 0));
    }

    void setFlagMUL(unsigned char a, unsigned char b, int result)
    {
        zf = of = cf = 0;
        zf = ((unsigned char)result == 0);
        cf = (result > 255);
        of = (cf == 1);
    }

    void setFlagCMP(unsigned char a, unsigned char b, int result)
    {
        zf = of = cf = 0;
        if (result == 0)
            zf = 1;
        else if (result > 0)
            cf = 1;
        else
            of = 1;
    }

    Instruction* parseInstruction(uint32_t command);
    void loadCode(const std::string& filename);
    void runCode();
};

class opPRINT : public Instruction
{
public:
    opPRINT(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

    virtual void execute(VMContext& c) override
    {
        unsigned char valueToPrint = 0;

        if (flag == 0b10)
        {
            valueToPrint = c.getRegisterValue(dest);
        }
        else if (flag == 0b11)
        {
            valueToPrint = dest;
        }
        else
        {
            throw std::runtime_error("PRINT 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        std::cout << std::dec << (int)valueToPrint << std::endl;
        c.pc++;
    }
};

class opMOV : public Instruction
{
public:
    opMOV(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

    virtual void execute(VMContext& c) override
    {
        switch (flag)
        {
        case 0b00:
        {
            unsigned char srcVal = c.getRegisterValue(src);
            c.setRegisterValue(dest, srcVal);
            break;
        }

        case 0b01:
        {
            c.setRegisterValue(dest, src);
            break;
        }

        case 0b10:
        case 0b11:
            throw std::runtime_error("MOV 오류: 단일 오퍼랜드 모드 지원 안 함.");

        default:
            throw std::runtime_error("MOV 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        c.pc++;
    }
};

class opADD : public Instruction
{
public:
    opADD(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

    virtual void execute(VMContext& c) override
    {
        int result = 0;

        switch (flag)
        {
        case 0b00:
        {
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = c.getRegisterValue(src);
            result = a + b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagADD(a, b, result);
            break;
        }

        case 0b01:
        {
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = src;
            result = a + b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagADD(a, b, result);
            break;
        }

        case 0b10:
        case 0b11:
            throw std::runtime_error("ADD 오류: 단일 오퍼랜드 모드 지원 안 함.");

        default:
            throw std::runtime_error("ADD 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        c.pc++;
    }
};

class opPUSH : public Instruction
{
public:
    opPUSH(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

    virtual void execute(VMContext& c) override
    {
        unsigned char value = 0;

        if (flag == 0b10)
        {
            value = c.getRegisterValue(dest);
        }
        else if (flag == 0b11)
        {
            value = dest;
        }
        else
        {
            throw std::runtime_error("PUSH 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        c.push(value);
        c.pc++;
    }
};

class opPOP : public Instruction
{
public:
    opPOP(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

    virtual void execute(VMContext& c) override
    {
        if (flag != 0b10)
        {
            throw std::runtime_error("POP 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        unsigned char value = c.pop();
        c.setRegisterValue(dest, value);

        c.pc++;
    }
};

class opSUB : public Instruction
{
public:
    opSUB(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

    virtual void execute(VMContext& c) override
    {
        int result = 0;

        switch (flag)
        {
        case 0b00:
        {
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = c.getRegisterValue(src);
            result = a - b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagSUB(a, b, result);
            break;
        }

        case 0b01:
        {
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = src;
            result = a - b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagSUB(a, b, result);
            break;
        }

        case 0b10:
        case 0b11:
            throw std::runtime_error("SUB 오류: 단일 오퍼랜드 모드 지원 안 함.");

        default:
            throw std::runtime_error("SUB 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        c.pc++;
    }
};

class opMUL : public Instruction
{
public:
    opMUL(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

    virtual void execute(VMContext& c) override
    {
        int result = 0;

        switch (flag)
        {
        case 0b00:
        {
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = c.getRegisterValue(src);
            result = a * b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagMUL(a, b, result);
            break;
        }

        case 0b01:
        {
            unsigned char a = c.getRegisterValue(dest);
            unsigned char b = src;
            result = a * b;
            c.setRegisterValue(dest, (unsigned char)result);
            c.setFlagMUL(a, b, result);
            break;
        }

        case 0b10:
        case 0b11:
            throw std::runtime_error("MUL 오류: 단일 오퍼랜드 모드 지원 안 함.");

        default:
            throw std::runtime_error("MUL 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        c.pc++;
    }
};

class opCMP : public Instruction
{
public:
    opCMP(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

    virtual void execute(VMContext& c) override
    {
        unsigned char left = c.getRegisterValue(dest);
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
            throw std::runtime_error("CMP 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        int result = (int)left - (int)right;
        c.setFlagCMP(left, right, result);

        c.pc++;
    }
};

class opBE : public Instruction
{
public:
    opBE(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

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
            throw std::runtime_error("BE 오류: 잘못된 flag " + std::to_string((int)flag));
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
    opBNE(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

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
            throw std::runtime_error("BNE 오류: 잘못된 flag " + std::to_string((int)flag));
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
    opJMP(unsigned char s, unsigned char d, unsigned char f, unsigned char r)
        : Instruction(s, d, f, r) {
    }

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
            throw std::runtime_error("JMP 오류: 잘못된 flag " + std::to_string((int)flag));
        }

        c.pc = target;
    }
};

const char* opName(unsigned char op)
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

Instruction* VMContext::parseInstruction(uint32_t command)
{
    unsigned char opcode = (command & OPCODE_MASK) >> OPCODE_SHIFT;
    unsigned char flag = (command & FLAG_MASK) >> FLAG_SHIFT;
    unsigned char res = (command & RESERVED_MASK) >> RESERVED_SHIFT;
    unsigned char src = (command & SRC_MASK) >> SRC_SHIFT;
    unsigned char dest = (command & DEST_MASK);

    switch (opcode)
    {
    case OPCODE_PRINT:
        return new opPRINT(src, dest, flag, res);
    case OPCODE_MOV:
        return new opMOV(src, dest, flag, res);
    case OPCODE_ADD:
        return new opADD(src, dest, flag, res);
    case OPCODE_POP:
        return new opPOP(src, dest, flag, res);
    case OPCODE_PUSH:
        return new opPUSH(src, dest, flag, res);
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
        throw std::runtime_error("알수 없는 opcode");
    }
}

void VMContext::loadCode(const std::string& filename)
{
    std::ifstream file(filename, std::ios::binary | std::ios::in);

    if (!file.is_open())
    {
        throw std::runtime_error("오류: " + filename + " 파일을 열 수 없습니다.");
    }

    uint32_t command;
    while (file.read(reinterpret_cast<char*>(&command), sizeof(command)))
    {
        command = swap_endian(command);
        Instruction* inst = parseInstruction(command);
        if (inst)
        {
            code.push_back(inst);
        }
        else
        {
            throw std::runtime_error("알 수 없는 Opcode");
        }
    }

    file.close();
}

void VMContext::runCode()
{
    while (pc < code.size())
    {
        Instruction* currentInstruction = code[pc];
        currentInstruction->execute(*this);
    }
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "오류: 파일이 입력되지 않았음" << std::endl;
        std::cerr << "사용법: " << argv[0] << " <filename.bin>" << std::endl;
        return 1;
    }
    std::string filename = argv[1];

    try
    {
        VMContext myVM;
        myVM.loadCode(filename);
        myVM.runCode();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0;
}
