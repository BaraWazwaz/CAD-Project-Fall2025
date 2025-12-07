#include <iostream>
#include <iomanip>
#include <vector>
#include <queue>
#include <set>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <fstream>
#include <sstream>

class Memory {
public:
    Memory() = default;
    Memory(char p, size_t l) : prefix(p), location(l) {}
    inline bool operator==(const Memory& m) const {
        return prefix == m.prefix and location == m.location;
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
    size_t index;
    std::string operation;
    std::vector<Memory> destination;
    std::vector<Memory> source;
    Format format;

    inline bool operator<(const Instruction& i) const {
        return index < i.index;
    }

    Instruction() = default;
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
        } else  {
            format = Format::R_FORMAT;
        }
    }
    
    inline static Memory to_memory(const std::string& location) {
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

class Dependency {
public:
    enum class Type { RAW, WAR, WAW };
    size_t index_first;
    size_t index_second;
    Type type;
    inline bool operator<(const Dependency& d) const {
        return std::tie(index_first, index_second, type) < std::tie(d.index_first, d.index_second, type);
    }
};

enum class Stage : short { IF, RR, IE, MA, WB, NA };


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

std::ostream& operator<<(std::ostream& xout, const Stage& s) {
    switch(s) {
    case Stage::NA:
        xout << "NA";
        break;
    case Stage::IF:
        xout << "IF";
        break;
    case Stage::RR:
        xout << "RR";
        break;
    case Stage::IE:
        xout << "IE";
        break;
    case Stage::MA:
        xout << "MA";
        break;
    case Stage::WB:
        xout << "WB";
        break;
    }
    return xout;
}


std::vector<Instruction> read_from_file(const std::string& file_name) {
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
        instructions.emplace_back(instructions.size() + 1, line_parsed);
        if (Instruction::status != "ok")
            throw Instruction::status;
    }
    return instructions;
}

void write_to_file(const std::vector<std::unordered_map<Stage,long long>>& table, const std::string& file_name) {
    std::vector result (5, std::vector<std::string>(table.size()));
    
    auto to_string = [](Stage stage, long long instruction) {
        std::stringstream string;
        switch (instruction) {
        case 0: 
            string << "       "; 
            break;
        case -1: 
            string << "STALL  "; 
            break;
        default: 
            string << stage << " (" << instruction << ") ";
        }
        return string.str();
    };

    for (size_t time_state = 0; time_state < table.size(); ++time_state) {
        std::vector<std::pair<Stage,long long>> column (table[time_state].begin(), table[time_state].end());
        std::sort(column.begin(), column.end(), [](auto x, auto y) { return (int)x.first < (int)y.second; });
        for (auto& [stage, id] : column)
            result[(int)stage][time_state] = to_string(stage, id);
    }

    std::ofstream file_output (file_name);
    for (std::vector<std::string>& row : result) {
        for (const std::string& cell : row)
            file_output << cell;
        file_output << std::endl;
    }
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

void write_dependencies(const std::vector<Dependency>& dependencies, const std::string& file_name){
    std::ofstream file_output (file_name);
    for (auto& [i, j, d] : dependencies)
        file_output << d << " : I" << i << ", I" << j << std::endl;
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
                dependencies.emplace_back(i + 1, j + 1, d);
        }
    return dependencies;
}


class HazardResolver {
public:

    static void
    process(std::vector<Instruction>& instructions,
            const std::vector<Dependency>& dependencies,
            std::vector<std::unordered_map<Stage, long long>>& table)
    {
        reordering(instructions, dependencies);
        stalling(table, instructions, dependencies);
    }

private:

    static void 
    reordering(std::vector<Instruction>& instructions, 
               const std::vector<Dependency>& dependencies) 
    {
        bool had_stop = false;
        if (not instructions.empty() and instructions.back().operation == "stop") {
            instructions.pop_back();
            had_stop = true;
        }

        int n = instructions.size();
        if (n == 0)
            return;

        std::unordered_map<int, Instruction> instruction_getter;
        instruction_getter.reserve(n);
        for (auto &x : instructions)
            instruction_getter[x.index] = x;

        std::vector<std::vector<int>> graph(n + 1);
        std::vector<int> indeg(n + 1, 0);
        
        for (auto &d : dependencies) {
            int u = d.index_first  + 1;
            int v = d.index_second + 1;
            graph[u].push_back(v);
            indeg[v]++;
        }

        std::vector<int> latency(n + 1, 1);
        for (auto &[id, ins] : instruction_getter)
            if (ins.format == Instruction::Format::LOAD_STORE)
                latency[id] = 2;

        std::vector<int> crit(n + 1, 0);
        std::vector<int> indeg2 = indeg;
        std::queue<int> q;

        for (int i = 1; i <= n; i++)
            if (indeg2[i] == 0)
                q.push(i);

        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : graph[u]) {
                crit[v] = std::max(crit[v], crit[u] + latency[u]);
                if (--indeg2[v] == 0)
                    q.push(v);
            }
        }

        struct Node {
            int id;
            int pr;
            bool operator<(const Node &o) const { return pr < o.pr; }
        };

        std::priority_queue<Node> ready;
        for (int i = 1; i <= n; i++)
            if (indeg[i] == 0)
                ready.push({i, crit[i]});

        std::vector<Instruction> result;
        result.reserve(n);

        while (!ready.empty()) {
            int u = ready.top().id;
            ready.pop();

            result.push_back(instruction_getter[u]);

            for (int v : graph[u]) {
                if (--indeg[v] == 0)
                    ready.push({v, crit[v]});
            }
        }

        if (had_stop)
            result.emplace_back(result.size() + 1, std::vector<std::string>{"stop"});

        for (size_t i = 0; i < result.size(); ++i)
            result[i].index = i + 1;

        instructions = std::move(result);
    }

    static void 
    stalling(std::vector<std::unordered_map<Stage, long long>>& table, 
             std::vector<Instruction>& instructions, 
             const std::vector<Dependency>& dependencies) 
    {
        std::unordered_map<Stage, long long> empty_time_slot {
            {Stage::IF, 0},
            {Stage::RR, 0},
            {Stage::IE, 0},
            {Stage::MA, 0},
            {Stage::WB, 0}
        };
        table.assign(instructions.size() * 3, empty_time_slot);
        std::vector matrix (instructions.size() + 1, std::vector<std::vector<Dependency::Type>>(instructions.size() + 1));
        for (const Dependency& dependency : dependencies)
            matrix[dependency.index_second][dependency.index_first].push_back(dependency.type);
        
        std::unordered_map<size_t,Instruction> instruction_by_id;
        for (const Instruction& instruction : instructions)
            instruction_by_id[instruction.index] = instruction;
        
        size_t time_state_reached = 0;

        auto stall = [&table](size_t time_state) {
        };
        
        for (const Instruction& instruction : instructions) {
            while (table[time_state_reached][Stage::IF] != 0) {
                ++time_state_reached;
            }
            table[time_state_reached][Stage::IF] = instruction.index;
            bool needs_stall = false;
            for (size_t prequsite = 1; prequsite <= instructions.size(); ++prequsite) {
                for (auto& dependency : matrix[instruction.index][prequsite]) {
                    if (dependency == Dependency::Type::RAW and 
                        instruction_by_id[prequsite].format == Instruction::Format::LOAD_STORE and
                        table[time_state_reached][Stage::RR] == prequsite) 
                        {
                            needs_stall = true;
                            goto skip;
                        }
                    }
                }
            skip:
            if (not needs_stall) {
                table[time_state_reached + 1][Stage::RR] = instruction.index;
                table[time_state_reached + 2][Stage::IE] = instruction.index;
                table[time_state_reached + 3][Stage::MA] = instruction.index;
                table[time_state_reached + 4][Stage::WB] = instruction.index;
            } else {
                table[time_state_reached + 1][Stage::IF] = -1;
                table[time_state_reached + 1][Stage::RR] = -1;
                table[time_state_reached + 2][Stage::IE] = -1;
                table[time_state_reached + 3][Stage::MA] = -1;
                table[time_state_reached + 4][Stage::WB] = -1;
                table[time_state_reached + 2][Stage::RR] = instruction.index;
                table[time_state_reached + 3][Stage::IE] = instruction.index;
                table[time_state_reached + 4][Stage::MA] = instruction.index;
                table[time_state_reached + 5][Stage::WB] = instruction.index;
            }
        }
        while (table.back() == empty_time_slot) {
            table.pop_back();
        }
    }

};

int main() {
    std::vector<Instruction> instructions;
    try {
        instructions = read_from_file("input.txt");
    } catch (const std::string& message) {
        std::cout << "Error: " << message << std::endl;
        return 1;
    }
    // debug_instructions(instructions);
    std::vector<Dependency> dependencies = get_dependecies(instructions);
    // debug_dependencies(dependencies);

    std::vector<std::unordered_map<Stage, long long>> table;
    HazardResolver::process(instructions, dependencies, table);
    // debug_instructions(instructions);

    write_to_file(table, "pipeline.txt");
    write_dependencies(dependencies, "dependencies.txt");

    std::cerr << "No Exception" << std::endl;
    return 0;
}