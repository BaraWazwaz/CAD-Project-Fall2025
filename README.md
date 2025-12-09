# Project
- **Course**: Computer Architecture and Design
- **Topic**: Pipelining Hazards Resolving Simulation

# Students
| Name           | Student No. |
|:---------------|:-----------:|
| Bara Wazwaz    | 231019      |
| Yacoub Natsheh | 231064      |

# Walkthrough

## Files
| File                 | Usage                               |
|:---------------------|:------------------------------------|
| `README.md`          | documentation file                  |
| `main.cpp`           | actual code and implementation      |
| `input.txt`          | MIPS-like format instructions input |
| `pipeline.txt`       | python file input table             |
| `dependencies.txt`   | dependencies list output            |
| `visual.py`          | generates proper pipelining table   |

## Instructions Nature
| Instruction | Arg1 | Arg2 | Arg3 |
|:-----------:|:----:|:----:|:----:|
| stop        |      |      |      |
| lw          | dst  | off  | src  |
| sw          | src  | off  | dst  |
| add         | dst  | src1 | src2 |
| sub         | dst  | src1 | src2 |
| mul         | dst  | src1 | src2 |
| div         | dst  | src1 | src2 |
| mod         | dst  | src1 | src2 |
| and         | dst  | src1 | src2 |
| or          | dst  | src1 | src2 |
| xor         | dst  | src1 | src2 |
| not         | dst  | src  |      |
| sl          | dst  | src  |      |
| sr          | dst  | src  |      |
| slt         | dst  | src1 | src2 |
| bra         | dst  |      |      |
| bz          | dst  | src  |      |
| stall       |      |      |      |

## Features
- Data Hazards Resolving for Instructions of
  - R-Format
  - Load-Store-Format
- Textual and Visual Representation of the final Pipeline Table
- Textual Representation of the dependencies