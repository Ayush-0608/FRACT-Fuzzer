Compile target.cpp with -02 flag to minimize execution time of fuzzer
Target on execution takes command line argument for the magic sequence to check in its input. Default magic is bytes corresponding to 'FUZZ'. Argument -hex can be added for the magic sequence to be passed in hexadecimal format allowing magic values otherwise not possible with default string.
