CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -I..

SRCS_CONF = \
	../confParser/Token.cpp \
	../confParser/Tokenizer.cpp \
	../confParser/Directive.cpp \
	../confParser/Parser.cpp \
	../confParser/ConfigBuilder.cpp \
	../confParser/ConfigError.cpp \
	../confParser/ServerConfig.cpp \
	../confParser/ConfigParser.cpp

BINS = test_tokenizer test_parser test_configparser

all: $(BINS)

test_tokenizer: test_tokenizer.cpp $(SRCS_CONF)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_parser: test_parser.cpp $(SRCS_CONF)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_configparser: test_configparser.cpp $(SRCS_CONF)
	$(CXX) $(CXXFLAGS) $^ -o $@

run: all
	@echo "" && ./test_tokenizer;   echo ""
	@echo "" && ./test_parser;      echo ""
	@echo "" && ./test_configparser; echo ""

clean:
	rm -f $(BINS)

.PHONY: all run clean
