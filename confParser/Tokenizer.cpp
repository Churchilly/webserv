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
	LexHandler handler = NULL;


	if (isCommentStart(c))
		handler = NULL;
	else if (isSpecial(c))
		handler = &Tokenizer::lexSpecial;
	else if (isQuotedChar(c))
		handler = &Tokenizer::lexQuotedWord;
	else
		handler = &Tokenizer::lexUnquotedWord;
	
	return handler;
}

void	Tokenizer::tokenizeLine(const std::string& line) {
	Tokenizer::LexHandler handler = NULL;

	for  (std::size_t index = 0; index < line.size(); index = skipWhitespace(line, index)) {
		Tokenizer::LexHandler handler = getNextState(line[index]);
		if (handler == NULL) {
			break ;
		}

		_buffer.push_back((this->*handler)(line, index));
	}
}

Token	Tokenizer::lexQuotedWord(const std::string& line, std::size_t& index) {
	std::size_t start = index;

	index = line.find(line[start], index + 1);
	if (index == std::string::npos) {
		throw TokenizerException("missing terminating " + std::string(line[start], 1) + " character", _lineNum);
	}

	return Token(line.substr(start + 1, index++ - start - 1), Token::WORD, _lineNum);
}

Token	Tokenizer::lexUnquotedWord(const std::string& line, std::size_t& index) {
	std::size_t start = index;

	index = skipWhitespace(line, index);
	return Token(line.substr(start, index - start), Token::WORD, _lineNum);
}

Token	Tokenizer::lexSpecial(const std::string& line, std::size_t& index) {
	Token::TokenType type;

	switch (line[index++]) {
		case '{':
			type = Token::L_BRACE;
			break;
		case '}':
			type = Token::R_BRACE;
			break;
		case ';':
			type = Token::SEMICOLON;
			break;
		default:
			throw TokenizerException("unexpected special character", _lineNum);
	}
	
	return Token("", type, _lineNum);
}
