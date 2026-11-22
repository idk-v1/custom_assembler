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
#define TYPE_XXX 0b00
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
	byte paramCount;
	byte opcode;
	InstrFlags flags;
};

struct Instr
{
	byte opcode;
	size_t lineNum;
	size_t params[3];
};

std::vector<std::string> tokenize(const std::string& line)
{
	const char* ch = line.data();
	const char* start = ch;
	bool istoken = false;
	bool wastoken = false;
	std::vector<std::string> ret;

	while (*ch)
	{
		istoken = (*ch != ' ');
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
	if (0&&argc < 2)
	{
		puts("Too few arguments");
		return 1;
	}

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
	instrs["or" ] = InstrTmpl{ 3, 0x15, TYPE_REG, TYPE_REG, TYPE_REG, 0, 1 };
	instrs["inv"] = InstrTmpl{ 2, 0x16, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["cmp"] = InstrTmpl{ 2, 0x17, TYPE_REG, TYPE_REG, TYPE_XXX, 0, 0 };
	instrs["cmu"] = InstrTmpl{ 2, 0x18, TYPE_REG, TYPE_REG, TYPE_XXX, 0, 0 };
	instrs["mmv"] = InstrTmpl{ 2, 0x19, TYPE_RAM, TYPE_RAM, TYPE_XXX, 0, 0 };
	instrs["mov"] = InstrTmpl{ 2, 0x1A, TYPE_REG, TYPE_REG, TYPE_XXX, 0, 0 };
	instrs["lod"] = InstrTmpl{ 2, 0x1B, TYPE_RAM, TYPE_REG, TYPE_XXX, 0, 0 };
	instrs["sto"] = InstrTmpl{ 2, 0x1C, TYPE_REG, TYPE_RAM, TYPE_XXX, 0, 0 };
	instrs["ldi"] = InstrTmpl{ 2, 0x1D, TYPE_REG, TYPE_NUM, TYPE_XXX, 0, 0 };
	instrs["cfl"] = InstrTmpl{ 0, 0x1E, TYPE_XXX, TYPE_XXX, TYPE_XXX, 0, 0 };
	instrs["ghb"] = InstrTmpl{ 2, 0x1F, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["glb"] = InstrTmpl{ 2, 0x20, TYPE_REG, TYPE_REG, TYPE_XXX, 1, 0 };
	instrs["isz"] = InstrTmpl{ 1, 0x21, TYPE_REG, TYPE_XXX, TYPE_XXX, 0, 0 };

	std::map<std::string, size_t> variables;
	std::map<std::string, size_t> labels;
	std::vector<Instr> linesOut;

	std::ifstream file(argv[1]);
	if (!file)
	{
		printf("Unable to open \"%s\"\n", argv[1]);
		return 1;
	}
	
	std::string line;
	while (std::getline(file, line))
	{
		if (line.size())
		{
			size_t commentpos = line.find('#');
			if (commentpos != std::string::npos) // remove after comment
				line = line.substr(0, commentpos);
			std::vector<std::string> tokens = tokenize(line);
			if (tokens.size() == 1 && tokens[0].find(':') == tokens[0].size() - 1) // assume this is label
			{
				labels[tokens[0].substr(0, tokens[0].size() - 1)] = linesOut.size();
			}
			else if (tokens.size())
			{
				Instr instr = { 0 };
				if (instrs.find(tokens[0]) != instrs.end())
				{
					InstrTmpl tmpl = instrs[tokens[0]];
					instr.opcode = tmpl.opcode;
					instr.lineNum = linesOut.size();
					if (tmpl.paramCount >= 1 && tokens.size() >= 2)
					{
						if (tmpl.flags.type0 == TYPE_REG || tmpl.flags.type0 == TYPE_RAM)
						{
							if (variables.find(tokens[1]) == variables.end())
								variables[tokens[1]] = variables.size();
							instr.params[0] = variables[tokens[1]];
						}
						else if (tmpl.flags.type0 == TYPE_ROM)
						{
							instr.params[0] = labels[tokens[1]];
						}
						else if (tmpl.flags.type0 == TYPE_NUM)
						{
							instr.params[0] = std::stoull(tokens[1]);
						}
						if (tmpl.paramCount >= 2)
						{
							if (tmpl.flags.type1 == TYPE_REG || tmpl.flags.type1 == TYPE_RAM)
							{
								if (tokens.size() >= 3)
								{
									if (variables.find(tokens[2]) == variables.end())
										variables[tokens[2]] = variables.size();
									instr.params[1] = variables[tokens[2]];
								}
								else if (tmpl.flags.dupl1)
								{
									instr.params[1] = instr.params[0];
								}
								else
									printf("Missing parameter for %s\n", tokens[0].data());
							}
							else if (tmpl.flags.type1 == TYPE_ROM)
							{
								if (tokens.size() >= 3)
									instr.params[1] = labels[tokens[2]];
								else if (tmpl.flags.dupl1)
									instr.params[1] = instr.params[0];
								else
									printf("Missing parameter for %s\n", tokens[0].data());
							}
							else if (tmpl.flags.type1 == TYPE_NUM)
							{
								if (tokens.size() >= 3)
									instr.params[1] = std::stoull(tokens[2]);
								else if (tmpl.flags.dupl1)
									instr.params[1] = instr.params[0];
								else
									printf("Missing parameter for %s\n", tokens[0].data());
							}
							if (tmpl.paramCount >= 3)
							{
								if (tmpl.flags.type2 == TYPE_REG || tmpl.flags.type2 == TYPE_RAM)
								{
									if (tokens.size() >= 4)
									{
										if (variables.find(tokens[3]) == variables.end())
											variables[tokens[3]] = variables.size();
										instr.params[2] = variables[tokens[3]];
									}
									else if (tmpl.flags.dupl2)
									{
										instr.params[2] = instr.params[0];
									}
									else
										printf("Missing parameter for %s\n", tokens[0].data());
								}
								else if (tmpl.flags.type2 == TYPE_ROM)
								{
									if (tokens.size() >= 4)
										instr.params[2] = labels[tokens[3]];
									else if (tmpl.flags.dupl1)
										instr.params[2] = instr.params[0];
									else
										printf("Missing parameter for %s\n", tokens[0].data());
								}
								else if (tmpl.flags.type2 == TYPE_NUM)
								{
									if (tokens.size() >= 4)
										instr.params[2] = std::stoull(tokens[3]);
									else if (tmpl.flags.dupl1)
										instr.params[2] = instr.params[0];
									else
										printf("Missing parameter for %s\n", tokens[0].data());
								}
							}
						}
					}
					else if (tmpl.paramCount >= 1)
						printf("Missing parameter for %s\n", tokens[0].data());
					linesOut.push_back(instr);
				}
				else
					printf("Invalid instr %s\n", tokens[0].data());
			}
		}
	}

	file.close();

	if (linesOut.empty() || linesOut.back().opcode != 0x01) // insert halt if not there
	{
		Instr instr = { 0 };
		instr.opcode = 0x01;
		instr.lineNum = linesOut.size();
		linesOut.push_back(instr);
	}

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