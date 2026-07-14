
#include <iostream>
#include <cstdio>
#include <sstream>
#include <bitset>
#include "main.h"

unsigned char memory[1024 * 1024];



int main(int argc, char* argv[] )
{
	
	std::string szFileName = "C:\\Users\\Joseph\\source\\repos\\CPU\\CPU\\Test\\estcycles";//argv[1];

	FILE* pInstructionSet;
	fopen_s(&pInstructionSet, szFileName.c_str(), "rb");

	unsigned int dwIndex = 0;
	//unsigned int dwInstructionSetLength = (unsigned int) strlen(argv[1]);
	std::vector<bool> vBits;

	int bByteValue;
	while ((bByteValue = fgetc(pInstructionSet)) != EOF)
	{
		for (int dwInd = 7; dwInd >= 0; dwInd--)
		{
			bool b = (bByteValue >> dwInd) & 1;
			vBits.push_back(b);// , dwIndex);
			//++dwIndex;
		}
	}

	Registers registers;
	for (unsigned int dwInd = 0; dwInd < 10; ++dwInd)
	{
		registers.aReg[dwInd] = 0;
	}

	unsigned int dwStart = 0;
	while (8*registers.ip < vBits.size())
	{
		ReadLine(vBits, 8*registers.ip, registers);
	}
	PrintFinalRegisterValues(registers);
	DumpMemory();
	
	while (true) {}
}

// Read eight bits.
void ReadLine(std::vector<bool> bits, unsigned int dwStart, Registers& pRegisters)
{

	// Read first byte
	unsigned int dwInstruction = 0;
	unsigned int dwByte = 0;
	for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
	{
		if (bits[dwInd])
		{
			dwInstruction |= 1 << (7 - dwByte);
		}
		dwByte++;
	}
	dwStart += INSTRUCTION_LENGTH;

	InstructionCodeBits eOpcode = (InstructionCodeBits) AssignOpcode(dwInstruction);
	bool bExit = false;
	while (!bExit)
	{
		switch (eOpcode)
		{
		case MOVREGTOREG:
		case ADDREGTOREG:
		case SUBREGTOREG:
		case CMPREGTOREG:
		{
			ProcessRegisterToRegisterInstruction(dwInstruction, eOpcode, dwStart, bits, pRegisters);
			bExit = true;
			break;
		}
		case MOVIMMEDIATETOREG:
		case ADDCMPSUBIMMEDIATETOREG:
		{
			ProcessImmediateToRegisterInstruction(dwInstruction, eOpcode, dwStart, bits, pRegisters);
			bExit = true;
			break;
		}
		case MOVIMMEDIATE:
		case ADDIMMEDIATE:
		case SUBIMMEDIATE:
		case CMPIMMEDIATE:
		{
			ProcessImmediateInstruction(dwInstruction, eOpcode, dwStart, bits, pRegisters);
			bExit = true;
			break;
		}
		case JUMPEQUAL: 
		case JUMPLESS:
		case JUMPLESSEQUAL:
		case JUMPBELOW:
		case JUMPBELOWEQUAL:
		case JUMPPARITY:
		case JUMPOVERFLOW:
		case JUMPSIGN:
		case JUMPNOTEQUAL:
		case JUMPNOTLESS:
		case JUMPNOTLESSEQUAL:
		case JUMPNOTBELOW:
		case JUMPNOTBELOWEQUAL:
		case JUMPNOTPAR:
		case JUMPNOTOVERFLOW:
		case JUMPNOTSIGN:
		case LOOP:
		case LOOPZ:
		case LOOPNZ:
		case JUMPONCXZ:
		{
			ProcessJump(dwInstruction, eOpcode, dwStart, bits, pRegisters);
			bExit = true;
			break;
		}
		// A bunch of jump instructions go here!
		default:
			bExit = true;
			break;
		}
	}
}

inline void PrintInstruction(RegToRegInstruction pInstruction)
{
		std::cout
			<< GetCodeString(pInstruction.eCode, (Distinguisher)NONE)
			<< " "
			<< (pInstruction.bDest ? GetRegisterString(pInstruction.eReg) : GetLocation(pInstruction)).c_str()
			<< ", "
			<< (pInstruction.bDest ? GetLocation(pInstruction).c_str() : GetRegisterString(pInstruction.eReg))
			<< " CLOCKS: " << " +" << ComputeClocks(pInstruction)
			<<  std::endl;
}

inline void PrintInstruction(ImmediateInstruction pInstruction)
{
	std::cout
		<< GetCodeString(pInstruction.eCode, (Distinguisher)NONE)
		<< " "
		<< GetRegisterString(pInstruction.eRegister)
		<< ", "
		<< pInstruction.dwValue
	        << " CLOCKS +" << ComputeClocks(pInstruction)
		<< std::endl;
}

inline void PrintInstruction(ImmediateToRegInstruction pInstruction)
{
	std::cout
		<< GetCodeString(pInstruction.eCode, pInstruction.eDistinguisher)
		<< " "
		<< GetLocation(pInstruction)
		<< ", "
		<< pInstruction.dwValue
	        << " CLOCKS +" << ComputeClocks(pInstruction)
		<< std::endl;
}

inline void PrintInstruction(JumpInstruction pInstruction)
{
	std::cout
		<< GetCodeString(pInstruction.eCode, (Distinguisher)NONE)
		<< " "
		<< pInstruction.dwOffset
		<< std::endl;
}

inline static std::string GetLocation(RegToRegInstruction pInstruction)
{
	switch (pInstruction.eMod)
	{
	case EAC:
	{
		std::ostringstream oss;

		if (pInstruction.eRM == DIRECTADDRESS)
	        {
		  std::cout << "DIRECT_ADDRESs" << std::endl;
		  oss << "[" << ( pInstruction.dwDisplacement > 0 ? std::to_string(pInstruction.dwDisplacement) : "") << "]";
		}
		else
		  {
		oss << "[" << GetEffectiveAddressCalculation((EffectiveAddressCalculationBits)pInstruction.eRM) << "]";
		  }
		return oss.str();
	}
	case LoDisplacementEAC:
	{
		std::ostringstream oss;
		oss << "[" << GetEffectiveAddressCalculation((EffectiveAddressCalculationBits)pInstruction.eRM) << (pInstruction.dwDisplacement > 0 ? " + " + std::to_string(pInstruction.dwDisplacement) : "") << "]";
		return oss.str();
	}
	case HiDisplacementEAC:
	{
		std::ostringstream oss;
		oss << "[" << GetEffectiveAddressCalculation((EffectiveAddressCalculationBits)pInstruction.eRM) << (pInstruction.dwDisplacement > 0 ? " + " + std::to_string(pInstruction.dwDisplacement) : "") << "]";
		return oss.str();
	}
	case NoDisplacementOrEAC:
	{
		std::ostringstream oss;
		// In this case we displace depending on the wide bit
	       		pInstruction.eRM =(Register)((unsigned int)pInstruction.eRM + ( (pInstruction.bWide) ? 0 : 8));
	        
		oss << GetRegisterString(pInstruction.eRM);
                
	        return oss.str();
	}
	}
}

inline static std::string GetLocation(ImmediateToRegInstruction pInstruction)
{
	switch (pInstruction.eMod)
	{
	case EAC:
	{
	        std::ostringstream oss;
	        if (pInstruction.eRM == DIRECTADDRESS)
		  {
		    oss << "[" << ( pInstruction.dwDisplacement > 0 ? std::to_string(pInstruction.dwDisplacement) : "") << "]";
		  }
		else
		  {
		oss << "[" << GetEffectiveAddressCalculation((EffectiveAddressCalculationBits)pInstruction.eRM) << "]";
		  }
		return oss.str();
	}
	case LoDisplacementEAC:
	{
		std::ostringstream oss;
		oss << "[" << GetEffectiveAddressCalculation((EffectiveAddressCalculationBits)pInstruction.eRM) << (pInstruction.dwDisplacement > 0 ? " + " + std::to_string(pInstruction.dwDisplacement) : "") << "]";
		return oss.str();
	}
	case HiDisplacementEAC:
	{
		std::ostringstream oss;
		oss << "[" << GetEffectiveAddressCalculation((EffectiveAddressCalculationBits)pInstruction.eRM) << (pInstruction.dwDisplacement > 0 ? " + " + std::to_string(pInstruction.dwDisplacement) : "") << "]";
		return oss.str();
	}
	case NoDisplacementOrEAC:
	{
		std::ostringstream oss;
		// In this case we displace depending on the wide bit
	      
		pInstruction.eRM = (Register)((unsigned int)pInstruction.eRM + ((pInstruction.bWide) ? 0 : 8));
	        
		oss << GetRegisterString(pInstruction.eRM);
		
		return oss.str();
	}
	default:
	  {
	    std::ostringstream oss;
	    return oss.str();
	  }
	}
}

inline static const char* GetCodeString(InstructionCodeBits eInstruction, Distinguisher eDistinguisher)
{
	switch (eInstruction)
	{
	case MOVREGTOREG:
	case MOVIMMEDIATETOREG:
	case MOVIMMEDIATE:
	{
		return "mov";
	}
	case ADDREGTOREG:
	case ADDIMMEDIATE:
	{
		return "add";
	}
	case SUBREGTOREG:
	case SUBIMMEDIATE:
	{
		return "sub";
	}
	case CMPREGTOREG:
	case CMPIMMEDIATE:
	{
		return "cmp";
	}
	case ADDCMPSUBIMMEDIATETOREG:
	{
		switch (eDistinguisher)
		{
		case ADD:
			return "add";
		case SUB:
			return "sub";
		case CMP:
			return "cmp";
		}
	}
	case JUMPEQUAL:
	{
		return "je";
	}
	case JUMPLESS:
	{
		return "jl";
	}
	case JUMPLESSEQUAL:
	{
		return "jle";
	}
	case JUMPBELOW:
	{
		return "jb";
	}
	case JUMPBELOWEQUAL:
	{
		return "jbe";
	}
	case JUMPPARITY:
	{
		return "jp";
	}
	case JUMPOVERFLOW:
	{
		return "jo";
	}
	case JUMPSIGN:
	{
		return "js";
	}
	case JUMPNOTEQUAL:
	{
		return "jne";
	}
	case JUMPNOTLESS:
	{
		return "jnl";
	}
	case JUMPNOTLESSEQUAL:
	{
		return "jnle";
	}
	case JUMPNOTBELOW:
	{
		return "jnb";
	}
	case JUMPNOTBELOWEQUAL:
	{
		return "jnbe";
	}
	case JUMPNOTPAR:
	{
		return "jnp";
	}
	case JUMPNOTOVERFLOW:
	{
		return "jno";
	}
	case JUMPNOTSIGN:
	{
		return "jns";
	}
	case LOOP:
	{
		return "loop";
	}
	case LOOPZ:
	{
		return "loopz";
	}
	case LOOPNZ:
	{
		return "loopnz";
	}
	case JUMPONCXZ:
	{
		return "jcxz";
	}
	}

	return "ERROR";
}

inline static InstructionCodeBits AssignOpcode(unsigned int dwInstruction)
{
	unsigned int dwOpcode;
	InstructionCodeBits dwCode = MOVIMMEDIATE;

	if (((dwInstruction >> 4) & 0x000F) == MOVIMMEDIATE) 
	{
		dwCode = MOVIMMEDIATE;
	}
	else if (((dwInstruction >> 2) & 0x003F) == MOVREGTOREG)
	{
		dwCode = MOVREGTOREG;
	}
	else if (((dwInstruction >> 1) & 0x007F) == MOVIMMEDIATETOREG)
	{
		dwCode = MOVIMMEDIATETOREG;
	}
	else if (((dwInstruction >> 1) & 0x007F) == ADDIMMEDIATE)
	{
		dwCode = ADDIMMEDIATE;
	}
	else if (((dwInstruction >> 2) & 0x003F) == ADDREGTOREG)
	{
		dwCode = ADDREGTOREG;
	}
	else if (((dwInstruction >> 2) & 0x003F) == ADDCMPSUBIMMEDIATETOREG)
	{
		dwCode = ADDCMPSUBIMMEDIATETOREG;
	}
	else if (((dwInstruction >> 1) & 0x007F) == SUBIMMEDIATE)
	{
		dwCode = SUBIMMEDIATE;
	}
	else if (((dwInstruction >> 2) & 0x003F) == SUBREGTOREG)
	{
		dwCode = SUBREGTOREG;
	}
	else if (((dwInstruction >> 1) & 0x007F) == CMPIMMEDIATE)
	{
		dwCode = CMPIMMEDIATE;
	}
	else if (((dwInstruction >> 2) & 0x003F) == CMPREGTOREG)
	{
		dwCode = CMPREGTOREG;
	}
	else if ((dwInstruction & 0x00FF) == JUMPEQUAL)
	{
		dwCode = JUMPEQUAL;
	}
	else if ((dwInstruction & 0x00FF) == JUMPLESS)
	{
		dwCode = JUMPLESS;
	}
	else if ((dwInstruction & 0x00FF) == JUMPLESSEQUAL)
	{
		dwCode = JUMPLESSEQUAL;
	}
	else if ((dwInstruction & 0x00FF) == JUMPBELOW)
	{
		dwCode = JUMPBELOW;
	}
	else if ((dwInstruction & 0x00FF) == JUMPBELOWEQUAL)
	{
		dwCode = JUMPBELOWEQUAL;
	}
	else if ((dwInstruction & 0x00FF) == JUMPPARITY)
	{
		dwCode = JUMPPARITY;
	}
	else if ((dwInstruction & 0x00FF) == JUMPOVERFLOW)
	{
		dwCode = JUMPOVERFLOW;
	}
	else if ((dwInstruction & 0x00FF) == JUMPSIGN)
	{
		dwCode = JUMPSIGN;
	}
	else if ((dwInstruction & 0x00FF) == JUMPNOTEQUAL)
	{
		dwCode = JUMPNOTEQUAL;
	}
	else if ((dwInstruction & 0x00FF) == JUMPNOTLESS)
	{
		dwCode = JUMPNOTLESS;
	}
	else if ((dwInstruction & 0x00FF) == JUMPNOTLESSEQUAL)
	{
		dwCode = JUMPNOTLESSEQUAL;
	}
	else if ((dwInstruction & 0x00FF) == JUMPNOTBELOW)
	{
		dwCode = JUMPNOTBELOW;
	}
	else if ((dwInstruction & 0x00FF) == JUMPNOTBELOWEQUAL)
	{
		dwCode = JUMPNOTBELOWEQUAL;
	}
	else if ((dwInstruction & 0x00FF) == JUMPNOTPAR)
	{
		dwCode = JUMPNOTPAR;
	}
	else if ((dwInstruction & 0x00FF) == JUMPNOTOVERFLOW)
	{
		dwCode = JUMPNOTOVERFLOW;
	}
	else if ((dwInstruction & 0x00FF) == JUMPNOTSIGN)
	{
		dwCode = JUMPNOTSIGN;
	}
	else if ((dwInstruction & 0x00FF) == LOOP)
	{
		dwCode = LOOP;
	}
	else if ((dwInstruction & 0x00FF) == LOOPZ)
	{
		dwCode = LOOPZ;
	}
	else if ((dwInstruction & 0x00FF) == LOOPNZ)
	{
		dwCode = LOOPNZ;
	}
	else if ((dwInstruction & 0x00FF) == JUMPONCXZ)
	{
		dwCode = JUMPONCXZ;
	}
	else {
		// Handle unknown instruction
	}


	return dwCode;
}

inline static const char* GetEffectiveAddressCalculation(EffectiveAddressCalculationBits eEffectiveAddress)
{
	switch (eEffectiveAddress)
	{
	case EACBXSI:
	{
		return "bx + si";
	}
	case EACBXDI:
	{
		return "bx + di";
	}
	case EACBPSI:
	{
		return "bp + si";
	}
	case EACBPDI:
	{
		return "bp + di";
	}
	case EACSI:
	{
		return "si";
	}
	case EACDI:
	{
		return "di";
	}
	case EACBP:
	{
		return "bp";
	}
	case EACBX:
	{
		return "bx";
	}
	}
}

inline static const char* GetRegisterString(Register eRegister)
{
	switch (eRegister)
	{
	case AX:
	{
		return "ax";
	}
	case CX:
	{
		return "cx";
	}
	case DX:
	{
		return "dx";
	}
	case BX:
	{
		return "bx";
	}
	case SP:
	{
		return "sp";
	}
	case BP:
	{
		return "bp";
	}
	case SI:
	{
		return "si";
	}
	case DI:
	{
		return "di";
	}
	case AL:
	{
		return "al";
	}
	case CL:
	{
		return "cl";
	}
	case DL:
	{
		return "dl";
	}
	case BL:
	{
		return "bl";
	}
	case AH:
	{
		return "ah";
	}
	case CH:
	{
		return "ch";
	}
	case DH:
	{
		return "dh";
	}
	case BH:
	{
		return "bh";
	}
	}


	return "ERROR";
}

// Process
static void ProcessRegisterToRegisterInstruction(unsigned int dwInstruction, InstructionCodeBits eCodeBits, unsigned int dwStart, std::vector<bool> bits , Registers& pRegisters)
{
	RegToRegInstruction pInstruction;
	pInstruction.eCode = eCodeBits;
	pInstruction.bDest = (DestBit)(dwInstruction >> 1 & 0x0001);
	pInstruction.bWide = (WideBit)(dwInstruction & 0x0001);

	unsigned int dwRegisters = 0;
	unsigned int dwByte = 0;
	for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
	{
		if (bits[dwInd])
		{
			dwRegisters |= 1 << (7 - dwByte);
		}
		++dwByte;
	}
	dwStart += INSTRUCTION_LENGTH;

	RegisterInstruction pRegister;
	pRegister.bMod = (ModBits)((dwRegisters >> 6) & 0x0003);
	pRegister.eReg = (Register)(((dwRegisters >> 3) & 0x0007) + (pInstruction.bWide ? 0 : 8));
	pRegister.eRM = (Register)((((dwRegisters) & 0x0007)));

	bool bDispLo = ( pRegister.bMod == 0b00 && pRegister.eRM == DIRECTADDRESS ) || pRegister.bMod == 0b01 || pRegister.bMod == 0b10;
	bool bDispHi = ( pRegister.bMod == 0b00 && pRegister.eRM == DIRECTADDRESS ) ||  pRegister.bMod == 0b10;
        
         

	// Read potential offset:
	unsigned int dwOffset  = 0; 
	dwByte = 0;
	if (bDispLo)
	{
		for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
		{
			if (bits[dwInd])
			{
				dwOffset |= 1 << (7 - dwByte);
			}
			++dwByte;
		}
		dwStart += INSTRUCTION_LENGTH;
	}

	if (bDispHi)
	{
		dwByte = 0;
		for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
		{
			if (bits[dwInd])
			{
				dwOffset |= 1 << (15 - dwByte);
			}
			++dwByte;
		}
		dwStart += INSTRUCTION_LENGTH;
	}
	std::cout << dwOffset << std::endl;
	pInstruction.dwDisplacement = dwOffset;
	pInstruction.eMod = pRegister.bMod;
	pInstruction.eReg = pRegister.eReg; // : pRegister.eRM;
	pInstruction.eRM = pRegister.eRM; // : pRegister.eReg;

	std::cout << "HERE!" << std::endl;
	std::cout << pInstruction.eMod << std::endl;
	// Print Reg-To-Reg mov
	pRegisters.ip += (bDispHi) ? 4 : (bDispLo ? 3 : 2);
        
	// If its EAC we are dealing with memory (load or store)
	if (pInstruction.eMod == NoDisplacementOrEAC)
	  {
	  Compute(pInstruction, pRegisters);
	  }
        
	HandleMemory(pRegisters, pInstruction);
        
	PrintInstruction(pInstruction);
}

static void ProcessImmediateToRegisterInstruction(unsigned int dwInstruction, InstructionCodeBits eCodeBits, unsigned int dwStart, std::vector<bool> bits, Registers& pRegisters)
{
	ImmediateToRegInstruction pInstruction;
	pInstruction.eCode = eCodeBits;

	pInstruction.bS    = (bool)(dwInstruction >> 1 & 0x0001);
	pInstruction.bWide = (WideBit) (dwInstruction & 0x00000001);
	
	unsigned int dwRegisters = 0;
	unsigned int dwByte = 0;
	for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
	{
		if (bits[dwInd])
		{
			dwRegisters |= 1 << (7 - dwByte);
		}
		++dwByte;
	}
	dwStart += INSTRUCTION_LENGTH;
	pInstruction.eMod = (ModBits)((dwRegisters >> 6) & 0x0003);
	pInstruction.eDistinguisher = (Distinguisher)((dwRegisters >> 3) & 0x0007);
	pInstruction.eRM = (Register)((((dwRegisters) & 0x0007)));

	bool bDispLo = pInstruction.eMod == 0b01 || pInstruction.eMod == 0b10;
	bool bDispHi = pInstruction.eMod == 0b10;

	// Read potential offset:
	unsigned short dwOffset;
	dwOffset = 0;
	dwByte = 0;
	if (bDispLo)
	{
		for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
		{
			if (bits[dwInd])
			{
				dwOffset |= 1 << (7 - dwByte);
			}
			++dwByte;
		}
		dwStart += INSTRUCTION_LENGTH;
	}

	if (bDispHi)
	{
		dwByte = 0;
		for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
		{
			if (bits[dwInd])
			{
				dwOffset |= 1 << (15 - dwByte);
			}
			++dwByte;
		}
		dwStart += INSTRUCTION_LENGTH;
	}

	unsigned int dwValue = 0;
	dwByte = 0;
	for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
	{
		if (bits[dwInd])
		{
			dwValue |= (1 << 7 - dwByte);
		}
		dwByte++;
	}
	dwStart += INSTRUCTION_LENGTH;

	if (!pInstruction.bS && pInstruction.bWide)
	{
		dwByte = 0;
		for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
		{
			if (bits[dwInd])
			{
			  dwValue |= 1 << (15 - dwByte);
			}
			dwByte++;
		}
		dwStart += INSTRUCTION_LENGTH;
	}
	pInstruction.dwDisplacement = dwOffset;
	pInstruction.dwValue = dwValue;


	// Print Reg-To-Reg mov
	pRegisters.ip += (pInstruction.bWide && !pInstruction.bS) ? 4 : 3;
	pRegisters.ip += bDispHi ? 2 : (bDispLo ? 1 : 0);

	HandleMemory(pRegisters, pInstruction);
	if (pInstruction.eMod == NoDisplacementOrEAC)
	  {
 	  Compute(pInstruction, pRegisters);
	  }
	PrintInstruction(pInstruction);
}

static void ProcessJump(unsigned int dwInstruction, InstructionCodeBits dwCodeBits, unsigned int dwStart, std::vector<bool> bits, Registers& pRegisters)
{
	JumpInstruction pInstruction;

	pInstruction.eCode = dwCodeBits;

	unsigned int dwOffset = 0;
	unsigned int dwByte = 0;
	for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
	{
		if (bits[dwInd])
		{
		  dwOffset |= (1 << (7 - dwByte));
		}
		dwByte++;
	}
	dwStart += INSTRUCTION_LENGTH;
	pInstruction.dwOffset = dwOffset;
	

	
	Compute(pInstruction, pRegisters);
	pRegisters.ip+=2;
	PrintInstruction(pInstruction);
}

// Process Immediate Instructions
static void ProcessImmediateInstruction(unsigned int dwInstruction, InstructionCodeBits dwCodeBits, unsigned int dwStart, std::vector<bool> bits, Registers& pRegisters)
{
	ImmediateInstruction pInstruction;

	pInstruction.eCode = dwCodeBits;
	if (dwCodeBits == MOVIMMEDIATE )
	{
		pInstruction.bWide     = (WideBit)((dwInstruction >> 3) & 0x00000001);
		pInstruction.eRegister = (Register)((dwInstruction & 0x00000007) + (pInstruction.bWide ? 0 : 8));
	}
	else if (dwCodeBits == ADDIMMEDIATE || dwCodeBits == SUBIMMEDIATE || dwCodeBits == CMPIMMEDIATE)
	{
		pInstruction.bWide = (WideBit)((dwInstruction) & 0x00000001);
		pInstruction.eRegister = pInstruction.bWide ? AX : AL;
	}

	unsigned int dwOffset = 0;
	unsigned int dwByte = 0;
	for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
	{
		if (bits[dwInd])
		{
			dwOffset |= (1 << 7 - dwByte);
		}
		dwByte++;
	}
	dwStart += INSTRUCTION_LENGTH;

	if (pInstruction.bWide)
	{
		dwByte = 0;
		for (unsigned int dwInd = dwStart; dwInd < dwStart + INSTRUCTION_LENGTH; ++dwInd)
		{
			if (bits[dwInd])
			{
				dwOffset |= (1 << 15 - dwByte);
			}
			dwByte++;
		}
		dwStart += INSTRUCTION_LENGTH;
	}

	pInstruction.dwValue = dwOffset;

	pRegisters.ip += (pInstruction.bWide) ? 3 : 2;
	Compute(pInstruction, pRegisters);
        
	PrintInstruction(pInstruction);
}

inline void Compute(RegToRegInstruction& pInstruction, Registers& pRegisters)
{
	switch (pInstruction.eCode)
	{
	case MOVREGTOREG: // for move flags we do not need to compute flags
		if (pInstruction.bDest)
		{
			size_t dwDestRegIndex			= (size_t) pInstruction.eReg;
			size_t dwSourceRegIndex			= (size_t)pInstruction.eRM;
			pRegisters.aReg[dwDestRegIndex] = pRegisters.aReg[dwSourceRegIndex];
		}
		else
		{
			size_t dwDestRegIndex = (size_t)pInstruction.eRM;
			size_t dwSourceRegIndex = (size_t)pInstruction.eReg;
			pRegisters.aReg[dwDestRegIndex] = pRegisters.aReg[dwSourceRegIndex];
		} 
		break;
	case ADDREGTOREG:
		if (pInstruction.bDest)
		{
			size_t dwDestRegIndex = (size_t)pInstruction.eReg;
			size_t dwSourceRegIndex = (size_t)pInstruction.eRM;
			pRegisters.aReg[dwDestRegIndex] += pRegisters.aReg[dwSourceRegIndex];
			ComputeFlags(pRegisters.aReg[dwDestRegIndex], pRegisters);
		}
		else
		{
			size_t dwDestRegIndex = (size_t)pInstruction.eRM;
			size_t dwSourceRegIndex = (size_t)pInstruction.eReg;
			pRegisters.aReg[dwDestRegIndex] += pRegisters.aReg[dwSourceRegIndex];
			ComputeFlags(pRegisters.aReg[dwDestRegIndex], pRegisters);
		}
		break;
	case SUBREGTOREG:
		if (pInstruction.bDest)
		{
			size_t dwDestRegIndex = (size_t)pInstruction.eReg;
			size_t dwSourceRegIndex = (size_t)pInstruction.eRM;
			pRegisters.aReg[dwDestRegIndex] -= pRegisters.aReg[dwSourceRegIndex];
			ComputeFlags(pRegisters.aReg[dwDestRegIndex], pRegisters);

		}
		else
		{
			size_t dwDestRegIndex = (size_t)pInstruction.eRM;
			size_t dwSourceRegIndex = (size_t)pInstruction.eReg;
			pRegisters.aReg[dwDestRegIndex] -= pRegisters.aReg[dwSourceRegIndex];
			ComputeFlags(pRegisters.aReg[dwDestRegIndex], pRegisters);
		}
		break;
	case CMPREGTOREG:
		if (pInstruction.bDest)
		{
		  
			size_t dwDestRegIndex = (size_t)pInstruction.eReg;
			size_t dwSourceRegIndex = (size_t)pInstruction.eRM;
			ComputeFlags(pRegisters.aReg[dwDestRegIndex] - pRegisters.aReg[dwSourceRegIndex], pRegisters);

		}
		else
		{
			size_t dwDestRegIndex = (size_t)pInstruction.eRM;
			size_t dwSourceRegIndex = (size_t)pInstruction.eReg;
			ComputeFlags(pRegisters.aReg[dwDestRegIndex] - pRegisters.aReg[dwSourceRegIndex], pRegisters);
		}
		break;
	}
}

inline void Compute(ImmediateToRegInstruction& pInstruction, Registers& pRegisters)
{
	switch (pInstruction.eCode)
	{
	case MOVIMMEDIATETOREG:
	  		break;
	case ADDCMPSUBIMMEDIATETOREG:
		unsigned int dwIndex;
		switch (pInstruction.eDistinguisher)
		{
		case ADD:
			dwIndex = (size_t)pInstruction.eRM;
			pRegisters.aReg[dwIndex] += (unsigned int)pInstruction.dwValue;
			ComputeFlags(pRegisters.aReg[dwIndex], pRegisters);
			break;
		case SUB:
			dwIndex = (size_t)pInstruction.eRM;
			pRegisters.aReg[dwIndex] -= pInstruction.dwValue;
			ComputeFlags(pRegisters.aReg[dwIndex], pRegisters);
			break;
		case CMP:
			dwIndex = (size_t)pInstruction.eRM; // For cmp instruction, this should not be written to the reg struct.
			ComputeFlags(pRegisters.aReg[dwIndex] - pInstruction.dwValue, pRegisters);
			break;
		default:
			break;
		}
		break;
	}
}

inline void Compute(ImmediateInstruction& pInstruction, Registers& pRegisters)
{
	size_t dwIndex;
	switch (pInstruction.eCode)
	{
	case MOVIMMEDIATE:
		dwIndex = (size_t)pInstruction.eRegister;
		pRegisters.aReg[dwIndex] = (unsigned int)pInstruction.dwValue;
		break;
	case ADDIMMEDIATE:
		dwIndex = (size_t)pInstruction.eRegister;
		pRegisters.aReg[dwIndex] += (unsigned int)pInstruction.dwValue;
		ComputeFlags(pRegisters.aReg[dwIndex], pRegisters);
		break;
	case SUBIMMEDIATE:
		dwIndex = (size_t)pInstruction.eRegister;
		pRegisters.aReg[dwIndex] -= pInstruction.dwValue;
		ComputeFlags(pRegisters.aReg[dwIndex], pRegisters);
		break;
	case CMPIMMEDIATE:
		dwIndex = (size_t)pInstruction.eRegister; // For cmp instruction, this should not be written to the reg struct.
		ComputeFlags(pRegisters.aReg[dwIndex] - pInstruction.dwValue, pRegisters);
		break;
	}
}

inline void Compute(JumpInstruction& pInstruction, Registers& pRegisters)
{
	if (pInstruction.eCode == JUMPNOTEQUAL)
	{
	  
		if (!(pRegisters.flags & 0x0001))
		{
		
			pRegisters.ip += (pInstruction.dwOffset > 128) ? ( pInstruction.dwOffset - 256) : pInstruction.dwOffset;
		}
	}
}

inline void ComputeFlags(unsigned int dwVal, Registers& pRegisters)
{
	// Check zero
	if (dwVal == 0)
	{
		pRegisters.flags |= 0x0001;
	}
	else
	{
		pRegisters.flags &= 0xFFFE;
	}

	
	// Check sign
	if (dwVal & 0x8000)
	{
		pRegisters.flags |= 0x0002;
	}
	else
	{
		pRegisters.flags &= 0xFFFD;
	}
	
}

void HandleMemory(Registers& pRegisters, RegToRegInstruction pInstruction)
{

  if (pInstruction.eMod == NoDisplacementOrEAC) return;
  // This is a load
  if (pInstruction.bDest)
    {
      size_t szIndex = pInstruction.eReg;
      unsigned int dwDisplacement = DoEffectiveAddressCalculation(pRegisters, pInstruction);

      
      pRegisters.aReg[szIndex]  = LittleEndianLoad(dwDisplacement);     
    }
  else
    {
      size_t szIndex = pInstruction.eReg;
   
          unsigned int dwDisplacement = DoEffectiveAddressCalculation(pRegisters, pInstruction);
	  
	  unsigned int dwValue = pRegisters.aReg[szIndex];
	  LittleEndianStore(dwDisplacement,  dwValue);
	
    }
}


 inline int DoEffectiveAddressCalculation(Registers pRegisters, RegToRegInstruction pInstruction)
{
  EffectiveAddressCalculationBits eEffectiveAddress = (EffectiveAddressCalculationBits) pInstruction.eRM;
	switch (eEffectiveAddress)
	{
	case EACBXSI:
	{
	        
		return pRegisters.bx + pRegisters.si + pInstruction.dwDisplacement;
	}
	case EACBXDI:
	{
	  return pRegisters.bx + pRegisters.di + pInstruction.dwDisplacement;
	}
	case EACBPSI:
	{
	  return pRegisters.bp + pRegisters.si + pInstruction.dwDisplacement;
	}
	case EACBPDI:
	{
	  return pRegisters.bp + pRegisters.di + pInstruction.dwDisplacement;
	}
	case EACSI:
	{
		return pRegisters.si + pInstruction.dwDisplacement;
	}
	case EACDI:
	{
		return pRegisters.di + pInstruction.dwDisplacement;
	}
	case EACBP:
	{
		return pRegisters.bp + pInstruction.dwDisplacement;
	}
	case EACBX:
	{
	  return pRegisters.bx + pInstruction.dwDisplacement;
	}
	}
}

 inline int DoEffectiveAddressCalculation(Registers pRegisters, ImmediateToRegInstruction pInstruction)
{
  EffectiveAddressCalculationBits eEffectiveAddress = (EffectiveAddressCalculationBits) pInstruction.eRM;
	switch (eEffectiveAddress)
	{
	case EACBXSI:
	{
	        
		return pRegisters.bx + pRegisters.si + pInstruction.dwDisplacement;
	}
	case EACBXDI:
	{
	  return pRegisters.bx + pRegisters.di + pInstruction.dwDisplacement;
	}
	case EACBPSI:
	{
	  return pRegisters.bp + pRegisters.si + pInstruction.dwDisplacement;
	}
	case EACBPDI:
	{
	  return pRegisters.bp + pRegisters.di + pInstruction.dwDisplacement;
	}
	case EACSI:
	{
		return pRegisters.si + pInstruction.dwDisplacement;
	}
	case EACDI:
	{
		return pRegisters.di + pInstruction.dwDisplacement;
	}
	case EACBP:
	{
		return pRegisters.bp + pInstruction.dwDisplacement;
	}
	case EACBX:
	{
	  return pRegisters.bx + pInstruction.dwDisplacement;
	}
	}
}


void HandleMemory(Registers& pRegisters, ImmediateToRegInstruction pInstruction)
{
  // This is a load
  //if (pInstruction.bDest)
    //{
      //size_t szIndex = pInstruction.eMod;
      // pRegisters.aReg[szIndex]  = LittleEndianLoad(pInstruction.dwDisplacement);     
      //}
  //else
    //{
  if (pInstruction.eMod == NoDisplacementOrEAC) return;
  unsigned int dwDisplacement = DoEffectiveAddressCalculation(pRegisters, pInstruction);  
      LittleEndianStore(dwDisplacement, pInstruction.dwValue);
      //}
}

int LittleEndianLoad(unsigned int dwLoad)
{

  unsigned int dwLoadedValue;
  unsigned int dwMoveSize = 16; // 1, 2, 4 and is generally specified by the movb, movq instruction

  int returnValue = (memory[dwLoad+1] << 8) | memory[dwLoad];

  return returnValue;
}

void LittleEndianStore(unsigned int dwDisplacement, unsigned int dwValue)
{
  
  unsigned int highByte = (dwValue >> 8) & 0x0000FFFF;
  unsigned int lowByte  = (dwValue) & 0x0000FFFF;
  
  
  memory[dwDisplacement] = lowByte;
  memory[dwDisplacement + 1] = highByte;

}

void PrintFinalRegisterValues(const Registers& registers)
{
	std::cout
		<< "ax : " << registers.ax << std::endl
		<< "bx : " << registers.bx << std::endl
		<< "cx : " << registers.cx << std::endl
		<< "dx : " << registers.dx << std::endl
		<< "sp : " << registers.sp << std::endl
		<< "bp : " << registers.bp << std::endl
		<< "si : " << registers.si << std::endl
		<< "di : " << registers.di << std::endl;

	std::cout
		<< "Zero Flag :" << ((registers.flags & 0x0001) ? "True" : "False") << std::endl
		<< "Sign Flag :" << ((registers.flags & 0x0002) ? "True" : "False") << std::endl;
	std::cout
		<< "IP: " << ((registers.ip)) << std::endl;
}

int ComputeClocks(RegToRegInstruction pInstruction)
{
  int dwCycleCount = 0;
  if (pInstruction.eMod == 0b11)
  {
    if ( pInstruction.eCode == MOVREGTOREG)
    {
         dwCycleCount+=2;
    }
    else if (pInstruction.eCode == ADDREGTOREG)
    {
	dwCycleCount+=3;
    }
     
  }
  else
  {
    if (pInstruction.bDest)
    {
       if ( pInstruction.eCode == MOVREGTOREG)
	{
	  dwCycleCount+=8;
	}
       else if (pInstruction.eCode == ADDREGTOREG)
	{
	  dwCycleCount+=9;
	}
      

    }
    else
      {

	if ( pInstruction.eCode == MOVREGTOREG)
	{
	  dwCycleCount+=9;
	}
       else if (pInstruction.eCode == ADDREGTOREG)
	{
	  dwCycleCount+=16;
	}
       
      }

    if (pInstruction.eMod == 0b00 && pInstruction.eRM == DIRECTADDRESS)
      {
	dwCycleCount +=6; // DISPLACEMENT ONLY
      }
    else if (pInstruction.eMod == 0b00 && pInstruction.eRM != DIRECTADDRESS)
      {
	if (pInstruction.eRM == EACBP || pInstruction.eRM == EACBX || pInstruction.eRM == EACSI || pInstruction.eRM == EACDI)
	  {

            dwCycleCount +=5; // Base or index only

	  }
	else
	  {
	    dwCycleCount += 7;// BASE + INDEX CASE
	 }
       }
    else
     {
       if (pInstruction.eRM == EACBP || pInstruction.eRM == EACBX || pInstruction.eRM == EACSI || pInstruction.eRM == EACDI)
	 {
	   std::cout << "HERE" << pInstruction.eMod  << std::endl;
	   if ( pInstruction.dwDisplacement == 0 )
	     {
	       dwCycleCount+= 5;
	     }
	   else
	     {
              dwCycleCount += 9;
	     }
	      
	 }
       else
	 {

           dwCycleCount +=11;
	 }
       
     }

  }



  return dwCycleCount;
}

int ComputeClocks(ImmediateToRegInstruction pInstruction)
{
  int dwCycleCount = 0;


  return dwCycleCount;
}

int ComputeClocks(ImmediateInstruction pInstruction)
{
  int dwCycleCount = 0;


  return dwCycleCount;
}


void DumpMemory()
{
   	std::string szFileName = "C:\\Users\\Joseph\\source\\repos\\CPU\\CPU\\myrectangle.data";//argv[1];

	// Delete the file
	remove(szFileName.c_str());  // Delete the file

	FILE* pRectangleFile;
	fopen_s(&pRectangleFile, szFileName.c_str(), "wb");
	for (unsigned int dwInd = 0; dwInd < 1024 * 1024; ++dwInd)
	{
	  fputc(memory[dwInd], pRectangleFile);
	}

	fclose(pRectangleFile);


}
