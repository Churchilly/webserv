CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -I..

SRCS_PARSER_KIT = \
	../config/lexer/Token.cpp \
	../config/lexer/Tokenizer.cpp \
	../config/parser/Directive.cpp \
	../config/parser/Parser.cpp \
	../utils/Exception/BaseException.cpp

SRCS_VALIDATOR_KIT = \
	$(SRCS_PARSER_KIT) \
	../config/validator/AValidationPolicy.cpp \
	../config/validator/ValidationPolicy.cpp \
	../config/validator/Validator.cpp \
	../utils/Converter/Converter.cpp

BINS = test_parser_kit test_validator_kit

all: $(BINS)

test_parser_kit: parser/test_parser_kit.cpp $(SRCS_PARSER_KIT)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_validator_kit: validator/test_validator_kit.cpp $(SRCS_VALIDATOR_KIT)
	$(CXX) $(CXXFLAGS) $^ -o $@

run: all
	@echo "" && ./test_parser_kit;      echo ""
	@echo "" && ./test_validator_kit;   echo ""

clean:
	rm -f $(BINS)

.PHONY: all run clean
