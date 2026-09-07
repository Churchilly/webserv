CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -I..

SRCS_PARSER_KIT = \
	../config/lexer/Token.cpp \
	../config/lexer/Tokenizer.cpp \
	../config/parser/Directive.cpp \
	../config/parser/Parser.cpp \
	../config/directive/DirectiveRegistry.cpp \
	../utils/Exception/BaseException.cpp

SRCS_BUILDER_KIT = \
	$(SRCS_PARSER_KIT) \
	../config/Config.cpp \
	../config/RouteConfig.cpp \
	../config/ServerConfig.cpp \
	../config/builder/Builder.cpp \
	../utils/Converter/Converter.cpp

SRCS_REQUEST_KIT = \
	../http/Request.cpp \
	../http/Status.cpp

BINS = test_parser_kit test_builder_kit test_request_kit

all: $(BINS)

test_parser_kit: parser/test_parser_kit.cpp $(SRCS_PARSER_KIT)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_builder_kit: builder/test_builder_kit.cpp $(SRCS_BUILDER_KIT)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_request_kit: http/test_request_kit.cpp $(SRCS_REQUEST_KIT)
	$(CXX) $(CXXFLAGS) -I../http $^ -o $@

# the builder kit reads conf/default.conf, so the kits run from the repo root
run: all
	@echo "" && cd .. && ./tests/test_parser_kit;   echo ""
	@echo "" && cd .. && ./tests/test_builder_kit;  echo ""

# hata ispat / regresyon testleri: bugun [F] verenler BUGS.md bulgularidir
run-bugs: test_request_kit
	@echo "" && cd .. && ./tests/test_request_kit;  echo ""
	@cd .. && $(MAKE) --no-print-directory && python3 tests/integration/webserv_it.py

run-bugs-quick: test_request_kit
	@echo "" && cd .. && ./tests/test_request_kit;  echo ""
	@cd .. && $(MAKE) --no-print-directory && python3 tests/integration/webserv_it.py --quick

clean:
	rm -f $(BINS)

.PHONY: all run run-bugs run-bugs-quick clean
