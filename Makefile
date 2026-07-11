CXX             = c++
CXXFLAGS        = -Wall -Wextra -Werror -std=c++98 -I. -Icore -Ihttp -Iconfig -Iconfig/builder -Iconfig/directive -Iconfig/lexer -Iconfig/parser -Iutils/Converter -Iutils/Exception -Iutils/Logger -Iutils/Optional -Iutils/ScopeGuard
NAME            = webserv
OBJDIR          = obj

INCLUDES        = Master.hpp \
                  Client.hpp \
                  CGI.hpp \
                  Signal.hpp \
                  core/Events.hpp \
                  core/Server.hpp \
                  core/ServerClient.hpp \
                  core/ServerListener.hpp \
                  http/Request.hpp \
                  http/Response.hpp \
                  http/Status.hpp \
                  config/Config.hpp \
                  config/RouteConfig.hpp \
                  config/ServerConfig.hpp \
                  config/builder/Builder.hpp \
                  config/directive/DirectiveRegistry.hpp \
                  config/directive/DirectiveSchema.hpp \
                  config/lexer/Token.hpp \
                  config/lexer/Tokenizer.hpp \
                  config/parser/Directive.hpp \
                  config/parser/Parser.hpp \
                  utils/Converter/Converter.hpp \
                  utils/Exception/BaseException.hpp \
                  utils/Logger/Logger.hpp \
                  utils/Optional/Optional.hpp \
                  utils/ScopeGuard/ScopeGuard.hpp

SRC             = main.cpp \
                  Master.cpp \
                  Client.cpp \
                  CGI.cpp \
                  Signal.cpp \
                  core/Server.cpp \
                  core/ServerClient.cpp \
                  core/ServerListener.cpp \
                  http/Request.cpp \
                  http/Response.cpp \
                  http/Status.cpp \
                  config/Config.cpp \
                  config/RouteConfig.cpp \
                  config/ServerConfig.cpp \
                  config/builder/Builder.cpp \
                  config/directive/DirectiveRegistry.cpp \
                  config/lexer/Token.cpp \
                  config/lexer/Tokenizer.cpp \
                  config/parser/Directive.cpp \
                  config/parser/Parser.cpp \
                  utils/Converter/Converter.cpp \
                  utils/Exception/BaseException.cpp \
                  utils/Logger/Logger.cpp

OBJ             = $(patsubst %.cpp,$(OBJDIR)/%.o,$(SRC))
DEP             = $(OBJ:.o=.d)

all: $(NAME)
$(NAME): $(OBJ)
	@mkdir -p logs
	@chmod 755 logs
	$(CXX) $(CXXFLAGS) $(OBJ) -o $(NAME)

$(OBJDIR)/%.o: %.cpp $(INCLUDES)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(DEP)

clean:
	rm -rf $(OBJDIR)

fclean: clean
	@rm -rf logs
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re