#include "Tokenizer.hpp"

const std::string Tokenizer::WHITESPACE = " \t\n\r";

Tokenizer::Tokenizer(std::istream& in)
	:	_in(in),
		_buffer(),
		_eof(false) {}

Tokenizer::~Tokenizer() {}

bool	Tokenizer::isCommentStart(char c) const { return (c == '#'); }
bool	Tokenizer::isSpecial(char c) const { return (c == '{' || c == '}' || c == ';'); }
bool	Tokenizer::isQuotedChar(char c)	const { return (c == '"' || c == '\''); }
bool	Tokenizer::isWhitespace(char c)	const { return WHITESPACE.find(c) != std::string::npos; }

std::size_t	Tokenizer::skipWhitespace(const std::string& line, std::size_t i) {
	size_t index = line.find_first_not_of(WHITESPACE, i);
	
	return (index == std::string::npos) ? line.size() : index;
}

Tokenizer::LexHandler 	Tokenizer::getNextState(char c) const {
	LexHandler handler = nullptr;

	if (isWhitespace(c))
		handler = &Tokenizer::lexWord;
	else if (isCommentStart(c))
		handler = nullptr;
	else if (isSpecial(c))
		handler = &Tokenizer::lexSpecial;
	else if (isQuotedChar(c))
		handler = &Tokenizer::lexQuotedWord;
	else
		handler = &Tokenizer::lexUnquotedWord;
	
	return handler;
}

void Tokenizer::tokenizeLine(const std::string& line) {
	Tokenizer::LexHandler handler = nullptr;

	for  (std::size_t index = 0; index < line.size(); index = skipWhitespace(line, index)) {
		Tokenizer::LexHandler handler = getNextState(line[index]);
		if (handler == nullptr) {
			return ;
		}

		_buffer.push_back((this->*handler)(line, index));
	}
}

