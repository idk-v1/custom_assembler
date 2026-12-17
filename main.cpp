/*
	[]: optional, uses first operand

   abbr | full name            | flag in | flag out | Operands
   -----------------------------------------------------------------------------------------
	nop | no operation         | None    | None     |
	hlt | halt                 | None    | None     |
	jmp | jump unconditional   | None    | None     | Address
	jzo | jump is zero         | Zero    | None     | Address
	jls | jump if less than    | Less    | None     | Address
	jgr | jump if greater than | Greater | None     | Address
	jeq | jump if equal to     | Equal   | None     | Address
	jov | jump if overflow     | Overflow| None     | Address
	add | add                  | None    | Zero,Over| Left, Right, [Out]
	sub | subtract             | None    | Zero,Over| Left, Right, [Out]
	inc | increment            | None    | Zero,Over| Num, [Out]
	dec | decrement            | None    | Zero,Over| Num, [Out]
	mul | multiply             | None    | Zero,Over| Left, Right, [Out, Out+1] *1
	neg | negate               | None    | Zero     | Num, [Out]
	lsh | left shift           | None    | Zero     | Num, [Out]
	rsh | right shift          | None    | Zero     | Num, [Out]
	rss | signed right shift   | None    | Zero     | Num, [Out]
	lcl | left cycle shift     | None    | Zero     | Num, [Out]
	rcl | right cycle shift    | None    | Zero     | Num, [Out]
	xor | exclusive or         | None    | Zero     | Left, Right, [Out]
	and | and                  | None    | Zero     | Left, Right, [Out]
	or  | or                   | None    | Zero     | Left, Right, [Out]
	inv | invert bits          | None    | Zero     | Num, [Out]
	cmp | compare              | None    | Ls,Gr,Eq | Left, Right
	cmu | compare unsigned     | None    | Ls,Gr,Eq | Left, Right
	mmv | memory move          | None    | None     | Dest, Source
	mov | move                 | None    | None     | Dest, Source
	lod | load                 | None    | None     | Dest, Source
	sto | store                | None    | None     | Dest, Source
	ldi | load immediate       | None    | None     | Dest, Value or Address of Variable *2
	cfl | clear flags          | None    | All      |
	ghb | get high bit         | None    | None     | Num, [Out]
	glb | get low bit          | None    | None     | Num, [Out]
	isz | is zero              | None    | Zero     | Num
	sam | set address mode     | None    | AddrModes| Bits *3
	psh | push value           | None    | None     | Value or Address of Variable, Name *4
	pop | pop value            | None    | None     | Name *4
	cal | call function        | None    | None     | Address, [param1], [param2] *5
	ret | return from function | None    | None     | [Value] *6


	*1: Writes to Out and Out+1 (low and high)
	*2: Load Immediate can be used with the address of a variable for the immediate
	*3: Set Address Mode allows use of pointers
		Valid options: 3 bits, 0 meaning default mode, 1 meaning use value as address
		All 0s is much faster because the signal just passes thru
		Any being 1 has to wait until all that are needed are stored from registers
	*4: Push and pop do not use a name, the name is just for the assembler to use
		Increments/decrements the stack pointer
	*5: Call pushes the current instruction address onto the call stack,
		then jumps to the supplied address. Saves stack pointer to stack as well
		Call takes up to 2 optional values to use as parameters for the function,
		loading them into addresses sp+1 and sp+2.
		Additional parameters must be loaded into other registers.
		The return value of the function is the first value pushed to the stack.
		Will default to parameters being 0 if not used
	*6: Return pops from the call stack and returns to there.
		Also resets sp to what it was at the start of the call, keeping the return value
		Defaults to 0 if not used
*/





#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <map>

typedef uint8_t byte;

#define TYPE_REG 0b00
#define TYPE_ROM 0b01
#define TYPE_RAM 0b10
#define TYPE_NUM 0b11
#define TYPE_XXX 0b00 // use for not used values will not interfere with TYPE_REG
struct InstrFlags
{
	// types:
	// 00: Reg Addr
	// 01: ROM Addr
	// 10: RAM Addr
	// 11: Constant
	byte type0 : 2;
	byte type1 : 2;
	byte type2 : 2;
	// duplicate 1st to 2nd
	byte dupl1 : 1;
	// duplicate 1st to 3rd
	byte dupl2 : 1;
};

struct InstrTmpl
{
	byte paramCount = 0;
	byte opcode = 0;
	InstrFlags flags = { 0 };
};

struct InstrInt
{
	std::string opcode;
	size_t lineNum = 0;
	size_t srcLineNum = 0;
	std::string params[3];
};

struct Instr
{
	byte opcode = 0;
	size_t lineNum = 0;
	size_t params[3];
};

struct Condition
{
	std::string name;
	bool awaitIfEnd = false;
	bool awaitElseEnd = false;
	bool awaitLoopEnd = false;
	bool afterIf = false;
};

bool isNumber(const std::string& str, size_t* out)
{
	try
	{
		if (str.find("0b") != std::string::npos)
			*out = std::stoull(str.substr(2), NULL, 2);
		else
			*out = std::stoull(str, NULL, 0);
		return true;
	}
	catch (std::invalid_argument& e)
	{
		*out = 0;
		return false;
	}
}

std::vector<std::string> tokenize(const std::string& line)
{
	const char* ch = line.data();
	const char* start = ch;
	bool istoken = false;
	bool wastoken = false;
	std::vector<std::string> ret;

	while (*ch)
	{
		istoken = (*ch != ' ' && *ch != '\t');
		if (!wastoken && istoken)
			start = ch;
		if (wastoken && !istoken)
			ret.push_back(std::string(start, ch));
		++ch;
		wastoken = istoken;
	}
	istoken = false;
	if (wastoken && !istoken)
		ret.push_back(std::string(start, ch));

	return ret;
}

int main(int argc, char** argv)
{
	if (0 && argc < 2)
	{
		puts("Too few arguments");
		return 1;
	}

	std::ifstream file(argv[1]);
	if (!file)
	{
		printf("Unable to open \"%s\"\n", argv[1]);
		return 1;
	}

	std::vector<std::vector<std::string>> linesIn;
	std::string line;
	while (std::getline(file, line))
	{
		size_t commentpos = line.find('#');
		if (commentpos != std::string::npos) // remove after comment
			line = line.substr(0, commentpos);
		std::vector<std::string> tokens = tokenize(line);
		if (tokens.size())
			linesIn.push_back(tokens);
	}
	file.close();

	std::map<std::string, InstrTmpl> instrs;
	instrs["nop"] = InstrTmpl{ 0, 0x00, TYPE_XXX, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["hlt"] = InstrTmpl{ 0, 0x01, TYPE_XXX, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["jmp"] = InstrTmpl{ 1, 0x02, TYPE_ROM, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["jzo"] = InstrTmpl{ 1, 0x03, TYPE_ROM, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["jls"] = InstrTmpl{ 1, 0x04, TYPE_ROM, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["jgr"] = InstrTmpl{ 1, 0x05, TYPE_ROM, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["jeq"] = InstrTmpl{ 1, 0x06, TYPE_ROM, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["jov"] = InstrTmpl{ 1, 0x07, TYPE_ROM, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["add"] = InstrTmpl{ 3, 0x08, TYPE_REG, TYPE_REG, TYPE_REG, 0, 1 };
	instrs["sub"] = InstrTmpl{ 3, 0x09, TYPE_REG, TYPE_REG, TYPE_REG, 0, 1 };
	instrs["inc"] = InstrTmpl{ 2, 0x0A, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["dec"] = InstrTmpl{ 2, 0x0B, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["mul"] = InstrTmpl{ 3, 0x0C, TYPE_REG, TYPE_REG, TYPE_REG, 0, 1 };
	instrs["neg"] = InstrTmpl{ 2, 0x0D, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["lsh"] = InstrTmpl{ 2, 0x0E, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["rsh"] = InstrTmpl{ 2, 0x0F, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["rss"] = InstrTmpl{ 2, 0x10, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["lcl"] = InstrTmpl{ 2, 0x11, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["rcl"] = InstrTmpl{ 2, 0x12, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["xor"] = InstrTmpl{ 3, 0x13, TYPE_REG, TYPE_REG, TYPE_REG, 0, 1 };
	instrs["and"] = InstrTmpl{ 3, 0x14, TYPE_REG, TYPE_REG, TYPE_REG, 0, 1 };
	instrs["or"] = InstrTmpl{ 3, 0x15, TYPE_REG, TYPE_REG, TYPE_REG, 0, 1 };
	instrs["inv"] = InstrTmpl{ 2, 0x16, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["cmp"] = InstrTmpl{ 2, 0x17, TYPE_REG, TYPE_REG, TYPE_XXX, 0, 0 };
	instrs["cmu"] = InstrTmpl{ 2, 0x18, TYPE_REG, TYPE_REG, TYPE_XXX, 0, 0 };
	instrs["mmv"] = InstrTmpl{ 2, 0x19, TYPE_RAM, TYPE_RAM, TYPE_XXX, 0, 0 };
	instrs["mov"] = InstrTmpl{ 2, 0x1A, TYPE_REG, TYPE_REG, TYPE_XXX, 0, 0 };
	instrs["lod"] = InstrTmpl{ 2, 0x1B, TYPE_RAM, TYPE_REG, TYPE_XXX, 0, 0 };
	instrs["sto"] = InstrTmpl{ 2, 0x1C, TYPE_REG, TYPE_RAM, TYPE_XXX, 0, 0 };
	instrs["ldi"] = InstrTmpl{ 3, 0x1D, TYPE_REG, TYPE_REG, TYPE_NUM, 0, 1 }; // optional fixed address (param2)
	instrs["cfl"] = InstrTmpl{ 0, 0x1E, TYPE_XXX, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["ghb"] = InstrTmpl{ 2, 0x1F, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["glb"] = InstrTmpl{ 2, 0x20, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["isz"] = InstrTmpl{ 1, 0x21, TYPE_REG, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["sam"] = InstrTmpl{ 1, 0x22, TYPE_NUM, TYPE_XXX, TYPE_XXX, 0, 0 };

	std::map<std::string, size_t> variables;
	std::map<std::string, size_t> labels;
	std::vector<InstrInt> linesInt;
	std::vector<Instr> linesOut;

	std::vector<Condition> condStack;
	for (size_t i = 0; i < linesIn.size(); ++i)
	{
		std::vector<std::string>& tokens = linesIn[i];
		if (tokens.back().find(':') == tokens.back().size() - 1) // assume this is label
		{
			std::string name = tokens.back().substr(0, tokens.back().size() - 1);
			labels[name] = linesInt.size();
		}
		else if (tokens[0] == "loop" && tokens.size() >= 2)
		{
			Condition cond;
			cond.name = tokens[1];
			cond.awaitLoopEnd = true;
			condStack.push_back(cond);
			labels[tokens[1]] = linesInt.size();
		}
		else if (tokens[0] == "if" && tokens.size() >= 2)
		{
			Condition cond;
			cond.name = tokens[1];
			cond.awaitIfEnd = true;
			condStack.push_back(cond);
			labels[tokens[1] + "_t"] = linesInt.size();
		}
		else if (tokens[0] == "else" && tokens.size() >= 2)
		{
			if (condStack.size() == 0)
			{
				if (linesInt.size())
					printf("Else without if @%llu\n", linesInt.back().srcLineNum);
				else
					printf("Else without if\n");
			}

			// if needs jump to avoid else
			InstrInt instr;
			instr.lineNum = linesInt.size();
			instr.srcLineNum = i;
			instr.opcode = "jmp";
			instr.params[0] = condStack.back().name + "_after";
			instr.params[1] = "";
			instr.params[2] = "";
			linesInt.push_back(instr);

			labels[tokens[1] + "_f"] = linesInt.size();
			condStack.back().awaitElseEnd = true;
			condStack.back().afterIf = false;
		}
		else if (condStack.size() && condStack.back().afterIf) // either theres an else, or this thing makes a fake else, no jump needed tho
		{
			condStack.back().afterIf = false;
			labels[condStack.back().name + "_f"] = linesInt.size();
			labels[condStack.back().name + "_after"] = linesInt.size();
			condStack.pop_back();
		}
		else if (tokens.back().find('}') == tokens.back().size() - 1)
		{
			if (condStack.size() == 0)
			{
				if (linesInt.size())
					printf("Bracket without if,else,loop @%llu\n", linesInt.back().srcLineNum);
				else
					printf("Else without if,else,loop\n");
			}

			if (condStack.back().awaitIfEnd)
			{
				condStack.back().awaitIfEnd = false;
				condStack.back().afterIf = true;
				condStack.pop_back();
			}
			else if (condStack.back().awaitElseEnd)
			{
				condStack.back().awaitElseEnd = false;
				labels[condStack.back().name + "_after"] = linesInt.size();
				condStack.pop_back();
			}
			else if (condStack.back().awaitLoopEnd)
			{
				condStack.back().awaitLoopEnd = false;
				InstrInt instr;
				instr.lineNum = linesInt.size();
				instr.srcLineNum = i;
				instr.opcode = "jmp";
				instr.params[0] = condStack.back().name;
				instr.params[1] = "";
				instr.params[2] = "";
				linesInt.push_back(instr);
				condStack.pop_back();
			}
		}
		else if (tokens.back().find('{') == tokens.back().size() - 1) {} // not technically neccesary
		else if (tokens.size())
		{
			InstrInt instr;
			instr.lineNum = linesInt.size();
			instr.srcLineNum = i;
			instr.opcode = tokens[0];
			instr.params[0] = tokens.size() >= 2 ? tokens[1] : "";
			instr.params[1] = tokens.size() >= 3 ? tokens[2] : "";
			instr.params[2] = tokens.size() >= 4 ? tokens[3] : "";
			linesInt.push_back(instr);
		}
	}

	if (linesInt.empty() || linesInt.back().opcode != "hlt") // insert halt if not there
	{
		labels["exit"] = linesInt.size();
		InstrInt instr;
		instr.opcode = "hlt";
		instr.params[0] = "";
		instr.params[1] = "";
		instr.params[2] = "";
		instr.srcLineNum = linesInt.size();
		instr.lineNum = linesOut.size();
		linesInt.push_back(instr);
	}

	for (auto& i : linesInt)
	{
		Instr instr = { 0 };
		if (instrs.find(i.opcode) == instrs.end())
		{
			printf("Invalid opcode @%llu:%s\n", i.srcLineNum, i.opcode.data());
			break;
		}
		InstrTmpl tmpl = instrs[i.opcode];
		instr.opcode = tmpl.opcode;

		if (tmpl.paramCount >= 1)
		{
			if (i.params[0] == "")
			{
				printf("Missing parameter for %s\n", i.opcode.data());
			}
			else
			{
				if (tmpl.flags.type0 == TYPE_REG || tmpl.flags.type0 == TYPE_RAM)
				{
					if (isNumber(i.params[0], &instr.params[0]));
					else
					{
						if (i.params[0].find('[') != std::string::npos)
						{
							size_t start = i.params[0].find('[') + 1;
							size_t end = i.params[0].find(']');
							size_t len = std::stoull(i.params[0].substr(start, end - start));
							std::string name = i.params[0].substr(0, start - 1);

							if (variables.find(name) == variables.end())
							{
								variables[name] = variables.size();
								for (size_t i = 1; i < len; ++i)
									variables[name + "_" + std::to_string(i)] = variables.size();
							}
							instr.params[0] = variables[name];
						}
						else
						{
							if (variables.find(i.params[0]) == variables.end())
								variables[i.params[0]] = variables.size();
							instr.params[0] = variables[i.params[0]];
						}
					}
				}
				else if (tmpl.flags.type0 == TYPE_ROM)
				{
					if (isNumber(i.params[0], &instr.params[0]));
					else
						instr.params[0] = labels[i.params[0]];
				}
				else if (tmpl.flags.type0 == TYPE_NUM)
				{
					isNumber(i.params[0], &instr.params[0]);
				}
			}
		}
		// yes, these do need to be out of order
		// ldi fixed address is 3rd param, needs to modify addr before
		// rare case of init to pointer of self, with fixed addr
		if (tmpl.paramCount >= 3)
		{
			if (i.params[2] == "")
			{
				if (tmpl.flags.dupl2)
				{
					if (i.opcode != "ldi")
						instr.params[2] = instr.params[0];
				}
				else
					printf("Missing parameter for %s\n", i.opcode.data());
			}
			else
			{
				if (tmpl.flags.type2 == TYPE_REG || tmpl.flags.type2 == TYPE_RAM)
				{
					if (isNumber(i.params[2], &instr.params[2]));
					else
					{
						if (variables.find(i.params[2]) == variables.end())
							variables[i.params[2]] = variables.size();
						instr.params[2] = variables[i.params[2]];
					}
				}
				else if (tmpl.flags.type2 == TYPE_ROM)
				{
					if (isNumber(i.params[2], &instr.params[2]));
					else
						instr.params[2] = labels[i.params[2]];
				}
				else if (tmpl.flags.type2 == TYPE_NUM)
				{
					if (i.opcode == "ldi")
						isNumber(i.params[2], &instr.params[0]);
					else
						isNumber(i.params[2], &instr.params[2]);
				}
			}
		}
		if (tmpl.paramCount >= 2)
		{
			if (i.params[1] == "")
			{
				if (tmpl.flags.dupl1)
					instr.params[1] = instr.params[0];
				else
					printf("Missing parameter for %s\n", i.opcode.data());
			}
			else
			{
				if (tmpl.flags.type1 == TYPE_REG || tmpl.flags.type1 == TYPE_RAM)
				{
					if (isNumber(i.params[1], &instr.params[1]));
					else
					{
						if (variables.find(i.params[1]) == variables.end())
							variables[i.params[1]] = variables.size();
						instr.params[1] = variables[i.params[1]];
					}
				}
				else if (tmpl.flags.type1 == TYPE_ROM)
				{
					if (isNumber(i.params[1], &instr.params[1]));
					else
						instr.params[1] = labels[i.params[1]];
				}
				else if (tmpl.flags.type1 == TYPE_NUM)
				{
					isNumber(i.params[1], &instr.params[1]);
				}
			}
		}

		// hacky fix for making sure arrays are at the right spots
		if (i.opcode == "ldi")
		{
			if (i.params[2] != "")
			{
				if (i.params[0].find('[') != std::string::npos)
				{
					size_t start = i.params[0].find('[') + 1;
					size_t end = i.params[0].find(']');
					size_t len = std::stoull(i.params[0].substr(start, end - start));
					std::string name = i.params[0].substr(0, start - 1);
					size_t val = variables[name];
					for (size_t i = 1; i < len; ++i)
						variables[name + "_" + std::to_string(i)] = val + i;
				}
			}
		}

		linesOut.push_back(instr);
	}

	for (auto& v : variables)
		printf("%s: %02zX\n", v.first.data(), v.second);

	bool printLineNum = (argc >= 3 && std::string(argv[2]).find('#') != std::string::npos);
	bool printHex0x = (argc >= 3 && std::string(argv[2]).find('x') != std::string::npos);
	bool printCopyable = (argc >= 3 && std::string(argv[2]).find('c') != std::string::npos);
	if (!printCopyable)
	{
		for (size_t i = 0; i < linesOut.size(); ++i)
		{
			if (argc >= 3 && printLineNum && printHex0x)
			{
				printf("0x%02zX 0x%02hhX 0x%02zX 0x%02zX 0x%02zX\n",
					linesOut[i].lineNum,
					linesOut[i].opcode,
					linesOut[i].params[0],
					linesOut[i].params[1],
					linesOut[i].params[2]);
			}
			else if (argc >= 3 && printHex0x)
			{
				printf("0x%02hhX 0x%02zX 0x%02zX 0x%02zX\n",
					linesOut[i].opcode,
					linesOut[i].params[0],
					linesOut[i].params[1],
					linesOut[i].params[2]);
			}
			else if (argc >= 3 && printLineNum)
			{
				printf("%02zX %02hhX %02zX %02zX %02zX\n",
					linesOut[i].lineNum,
					linesOut[i].opcode,
					linesOut[i].params[0],
					linesOut[i].params[1],
					linesOut[i].params[2]);
			}
			else
			{
				printf("%02hhX %02zX %02zX %02zX\n",
					linesOut[i].opcode,
					linesOut[i].params[0],
					linesOut[i].params[1],
					linesOut[i].params[2]);
			}
		}
	}
	else
	{
		for (size_t i = 0; i < linesOut.size(); ++i)
			printf("0x%02hhX%s", linesOut[i].opcode,
				i + 1 == linesOut.size() ? "" : ", ");
		printf("\n");
		for (size_t ii = 0; ii < 3; ++ii)
		{
			for (size_t i = 0; i < linesOut.size(); ++i)
				printf("0x%02zX%s", linesOut[i].params[ii],
					i + 1 == linesOut.size() ? "" : ", ");
			printf("\n");
		}
	}

	return 0;
}