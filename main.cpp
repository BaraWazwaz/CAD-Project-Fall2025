#include <iostream>
#include <vector>
#include <set>
#include <unordered_map>
#include <algorithm>
#include <fstream>
#include <sstream>

class Memory {
public:
    Memory() = default;
    Memory(char p, size_t l) : prefix(p), location(l) {}
    inline bool operator==(const Memory& m) const {
        return prefix != m.prefix and location != m.location;
    }
    char prefix;
    size_t location;
};

std::set<std::string>
dst_src_src = { "add", "sub", "mul", "div", "mod", "and", "or", "xor", "slt" },
dst_src     = { "not", "sl", "sr", "bz" },
dst         = { "bra" },
dst_off_src = { "lw" },
src_off_dst = { "sw" },
no_args     = { "stop" };

class Instruction {
public:
    enum class Format { R_FORMAT, LOAD_STORE, CONTROL };
    const size_t index;
    std::string operation;
    std::vector<Memory> destination;
    std::vector<Memory> source;
    Format format;

    Instruction(size_t idx, const std::vector<std::string>& line) :
        index(idx),
        operation(line[0])
    {
        if (dst_src_src.count(operation)) {
            if (line.size() != 4) {
                status = "arguments count is not compatable with operation";
                return;
            }
            destination.push_back(to_memory(line[1]));
            source.push_back(to_memory(line[2]));
            source.push_back(to_memory(line[3]));
        } else 
        if (dst_src.count(operation)) {
            if (line.size() != 3) {
                status = "arguments count is not compatable with operation";
                return;
            }
            destination.push_back(to_memory(line[1]));
            source.push_back(to_memory(line[2]));
        } else 
        if (dst.count(operation)) {
            if (line.size() != 2) {
                status = "arguments count is not compatable with operation";
                return;
            }
            destination.push_back(to_memory(line[1]));
        } else 
        if (dst_off_src.count(operation)) {
            if (line.size() != 4) {
                status = "arguments count is not compatable with operation";
                return;
            }
            destination.push_back(to_memory(line[1]));
            source.push_back(to_memory(line[3]));
        } else 
        if (src_off_dst.count(operation)) {
            if (line.size() != 4) {
                status = "arguments count is not compatable with operation";
                return;
            }
            destination.push_back(to_memory(line[3]));
            source.push_back(to_memory(line[1]));
        } else
        if (no_args.count(operation)) {
            if (line.size() != 1) {
                status = "arguments count is not compatable with operation";
                return;
            }
        } else {
            status = "operation is undefined";
            return;
        }

        if (operation == "lw" or operation == "sw") {
            format = Format::LOAD_STORE;
        } else 
        if (operation == "bra" or operation == "bz") {
            format = Format::CONTROL;
        } else {
            format = Format::R_FORMAT;
        }
    }
    
    static Memory to_memory(const std::string& location) {
        if (location.size() < 2) {
            status = "undefined address";
            return {};
        }
        char prefix = location[0];
        for (size_t i = 1; i < location.size(); ++i)
            if ((location[i] < '0' or '9' < location[i]) and location[i] != ' ') {
                status = "undefined address";
                return {};
            }
        size_t index = std::stoll(location.substr(1, location.size() - 1));
        return {prefix, index};
    }
    inline static std::string status = "ok";
};

std::vector<Instruction> read_file(const std::string& file_name) {
    std::ifstream file_input (file_name);
    std::vector<Instruction> instructions;
    std::string line;
    while (std::getline(file_input, line)) {
        if (line.empty())
            continue;
        std::stringstream string_in (line);
        std::string token;
        std::vector<std::string> line_parsed;
        while (string_in >> token)
            line_parsed.push_back(token);
        instructions.emplace_back(instructions.size(), line_parsed);
        if (Instruction::status != "ok")
            throw Instruction::status;
    }
    return instructions;
}

void debug_instructions(const std::vector<Instruction>& instructions) {
    for (const Instruction& instruction : instructions) {
        std::cout << instruction.index << ") " << instruction.operation << ":" << std::endl;
        std::cout << "\tsource: ";
        for (auto& [prefix, location] : instruction.source)
            std::cout << prefix << location << " ";
        std::cout << std::endl;
        std::cout << "\tdestination: ";
        for (auto& [prefix, location] : instruction.destination)
            std::cout << prefix << location << " ";
        std::cout << std::endl;
    }
}

class Dependency {
public:
    enum class Type { RAW, WAR, WAW };
    size_t index_first;
    size_t index_second;
    Type type;
};

std::ostream& operator<<(std::ostream& xout, const Dependency::Type& d) {
    switch(d) {
    case Dependency::Type::RAW:
        xout << "RAW";
        break;
    case Dependency::Type::WAR:
        xout << "WAR";
        break;
    case Dependency::Type::WAW:
        xout << "WAW";
        break;
    default:
        throw "Undefined Dependency::Type";
    }
    return xout;
}

std::vector<Dependency> get_dependecies(const std::vector<Instruction>& instructions) {
    std::vector<Dependency> dependencies;
    for (size_t i = 0; i < instructions.size(); ++i)
        for (size_t j = i + 1; j < instructions.size(); ++j) {
            std::set<Dependency::Type> found;
            const Instruction& x = instructions[i];
            const Instruction& y = instructions[j];
            for (const Memory& read : y.source)
                for (const Memory& write : x.destination)
                    if (read == write)
                        found.insert(Dependency::Type::RAW);
            for (const Memory& write : y.destination) {
                for (const Memory& readx : x.source)
                    if (write == readx)
                        found.insert(Dependency::Type::WAR);
                for (const Memory& writex : x.destination)
                    if (write == writex)
                        found.insert(Dependency::Type::WAW);
            }
            for (const Dependency::Type& d : found)
                dependencies.emplace_back(i, j, d);
        }
    return dependencies;
}

void debug_dependencies(const std::vector<Dependency>& dependencies) {
    for (auto& [i, j, d] : dependencies)
        std::cout << d << " : I" << i << ", I" << j << std::endl;
}

class Stage {
public:
    enum class Status : size_t {
        STALL = 0,
        IF = 1,
        OF = 2,
        IE = 3,
        MA = 4,
        WB = 5
    };
    Status status;
    size_t instruction;
};

int main() {
    std::vector<Instruction> instructions;
    try {
        instructions = read_file("input.txt");
    } catch (const std::string& message) {
        std::cout << "Error: " << message << std::endl;
        return 1;
    }
    debug_instructions(instructions);
    std::vector<Dependency> dependencies = get_dependecies(instructions);
    debug_dependencies(dependencies);

    std::cerr << "No Exception" << std::endl;
    return 0;
}