#pragma once
#include <vector>

#define INSTRUCTION_LENGTH 8



enum InstructionCode : unsigned int 
{
	MOV 
};

enum DestBit : bool
{
	Source = 0x0,
	Dest = 0x1,
};

enum Distinguisher
{
	ADD = 0b000,
	SUB = 0b101,
	CMP = 0b111,
	NONE = 0b1111111
};

enum InstructionCodeBits : unsigned int
{
	MOVIMMEDIATE = 0b1011,
	MOVREGTOREG = 0b100010,
	MOVIMMEDIATETOREG = 0b1100011,

	ADDIMMEDIATE = 0b0000010,
	ADDREGTOREG  = 0b000000,
	ADDCMPSUBIMMEDIATETOREG = 0b100000,

	SUBIMMEDIATE = 0b0010110,
	SUBREGTOREG = 0b001010,

	CMPIMMEDIATE = 0b0011110,
	CMPREGTOREG  = 0b001110,

	JUMPEQUAL	 = 0b01110100,
	JUMPLESS	 = 0b01111100,
	JUMPLESSEQUAL = 0b01111110,
	JUMPBELOW     = 0b01110010,
	JUMPBELOWEQUAL = 0b01110110,
	JUMPPARITY	   = 0b01111010,
	JUMPOVERFLOW   = 0b01110000,
	JUMPSIGN	   = 0b01111000,
	JUMPNOTEQUAL   = 0b01110101,
	JUMPNOTLESS    = 0b01111101,
	JUMPNOTLESSEQUAL = 0b01111111,
	JUMPNOTBELOW	 = 0b01110011,
	JUMPNOTBELOWEQUAL = 0b01110111,
	JUMPNOTPAR		  = 0b01111011,
	JUMPNOTOVERFLOW   = 0b01110001,
	JUMPNOTSIGN		  = 0b01111001,
	LOOP			  = 0b11100010,
	LOOPZ			  = 0b11100001,
	LOOPNZ			  = 0b11100000,
	JUMPONCXZ		  = 0b11100011,

};

enum WideBit : bool
{
	Standard = 0,
	Wide = 1
};

enum ModBits
{
	EAC				    = 0b00,
	LoDisplacementEAC   = 0b01,
	HiDisplacementEAC   = 0b10,
	NoDisplacementOrEAC = 0b11,
};

enum Register
{
	AX,
	CX,
	DX,
	BX,
	SP,
	BP,
	SI,
	DI,
	AL,
	CL,
	DL,
	BL,
	AH,
	CH,
	DH,
	BH
};

enum EffectiveAddressCalculationBits
{
	EACBXSI = 0b000,
	EACBXDI = 0b001,
	EACBPSI = 0b010,
	EACBPDI = 0b011,
	EACSI	 = 0b100,
	EACDI   = 0b101,
	DIRECTADDRESS = 0b110,
	EACBP   = 0b110,
	EACBX   = 0b111
};

struct RegToRegInstruction
{
	InstructionCodeBits eCode;
	DestBit		        bDest;
	WideBit			    bWide;
	ModBits				eMod;
	Register			eReg;
	Register			eRM;
	unsigned int        dwDisplacement;
};

struct ImmediateToRegInstruction
{
	InstructionCodeBits eCode;
	bool		        bS;
	WideBit			    bWide;
	ModBits				eMod;
	Register			eRM;
	Distinguisher		eDistinguisher;
	unsigned int        dwDisplacement;
	unsigned int		dwValue;
};

struct  ImmediateInstruction
{
	InstructionCodeBits eCode;
	WideBit				bWide;
	Register			eRegister;
	int					dwValue;
};

struct RegisterInstruction
{
	ModBits				bMod;
	Register            eReg;
	Register		    eRM;
};

struct JumpInstruction
{
	InstructionCodeBits eCode;
	unsigned int		dwOffset;
};

struct PrintRegisters
{
	Register eFirst;
	Register eSecond;
};

typedef union {
	struct {
		unsigned short ax;
		unsigned short cx;
		unsigned short dx;
		unsigned short bx;
		unsigned short sp;
		unsigned short bp;
		unsigned short si;
		unsigned short di;
		unsigned short flags;
		unsigned short ip;
	};
	unsigned short aReg[10];
} Registers;

int main(int argc, char* argv[]);

void ReadLine(std::vector<bool> vInstructionSet, unsigned int dwStart, Registers& pRegisters);

// Overloaded print methods
inline void PrintInstruction(RegToRegInstruction pInstruction);
inline void PrintInstruction(ImmediateToRegInstruction pInstruction);
inline void PrintInstruction(ImmediateInstruction pInstruction);

static void ProcessRegisterToRegisterInstruction(unsigned int dwInstruction, InstructionCodeBits eCode, unsigned int dwStart, std::vector<bool> bits,  Registers& pRegisters);
static void ProcessImmediateToRegisterInstruction(unsigned int dwInstruction, InstructionCodeBits eCode, unsigned int dwStart, std::vector<bool> bits,  Registers& pRegisters);
static void ProcessImmediateInstruction(unsigned int dwInstruction, InstructionCodeBits eCode, unsigned int dwStart, std::vector<bool> bits,  Registers& pRegisters);
static void ProcessJump(unsigned int dwInstruction, InstructionCodeBits dwCodeBits, unsigned int dwStart, std::vector<bool> bits,  Registers& pRegisters);

static void DumpMemory();

inline void Compute(RegToRegInstruction& pInstruction, Registers& pRegisters);
inline void Compute(ImmediateToRegInstruction& pInstruction, Registers& pRegisters);
inline void Compute(ImmediateInstruction& pInstruction, Registers& pRegisters);
inline void Compute(JumpInstruction& pInstruction, Registers& pRegisters);
inline void ComputeFlags(unsigned int dwInt, Registers& pRegisters);

// used in calculating offsets for mov / immediate instructions
inline static const char* GetEffectiveAddressCalculation(EffectiveAddressCalculationBits eEffectiveAddress);
inline static std::string GetLocation(RegToRegInstruction pInstruction);
inline static std::string GetLocation(ImmediateToRegInstruction pInstruction);

inline static const char* GetCodeString(InstructionCodeBits eInstruction, Distinguisher eDistinguisher);
inline static const char* GetRegisterString(Register eRegister);
inline static InstructionCodeBits AssignOpcode(unsigned int dwInstruction);
inline void PrintFinalRegisterValues( const Registers& pRegisters);

inline void HandleMemory(Registers& pRegisters, RegToRegInstruction pInstruction);
inline void HandleMemory(Registers& pRegisters, ImmediateToRegInstruction pInstruction);
inline void LittleEndianStore(unsigned int address,unsigned int value);
inline int LittleEndianLoad(unsigned int address);

static int DoEffectiveAddressCalculation(Registers pRegisters, RegToRegInstruction pInstruction);

static int DoEffectiveAddressCalculation(Registers pRegisters, ImmediateToRegInstruction pInstruction);
