#include "Tokenizer.hpp"

const std::string Tokenizer::WHITESPACE = " \t\n\r";

Tokenizer::Tokenizer(std::istream& in)
	:	_in(in),
		_buffer(),
		_lineNum(0) {}

Tokenizer::~Tokenizer() {}

bool	Tokenizer::isCommentStart(char c) const { return (c == '#'); }
bool	Tokenizer::isSpecial(char c) const { return (c == '{' || c == '}' || c == ';'); }
bool	Tokenizer::isQuotedChar(char c)	const { return (c == '"' || c == '\''); }
bool	Tokenizer::isUnquotedChar(char c)	const { return !isWhitespace(c) && !isSpecial(c) && !isCommentStart(c) && !isQuotedChar(c); }
bool	Tokenizer::isWhitespace(char c)	const { return WHITESPACE.find(c) != std::string::npos; }

bool	Tokenizer::empty() const { return _buffer.empty() && _in.eof(); }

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

	while (index < line.size() && isUnquotedChar(line[index])) {
    	++index;
	}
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
			throw TokenizerException("unexpected special character" + std::string(line[index - 1], 1), _lineNum);
	}
	
	return Token("", type, _lineNum);
}

/*	
	If no characters were extracted for whatever reason (not even the discarded delimiter), getline sets failbit and returns.
	https://en.cppreference.com/cpp/string/basic_string/getline
*/
bool 	Tokenizer::tokenize() {
	std::string	line;
	
	_lineNum++;
	if (std::getline(_in, line)) { /*boolean evaluation using the void* conversion*/
		tokenizeLine(line);
		return true;
	}

	if (!_in.eof()) {
		throw TokenizerException("error reading input", _lineNum);
	}

	return false;
}

const	Token& Tokenizer::peek() {
	return this->peek(0);
}

const	Token& Tokenizer::peek(std::size_t lookahead) {
	static const Token eof_sentinel("", Token::EOF_TOKEN, 0);
	
	if (lookahead < _buffer.size()) {
		return _buffer[lookahead];
	}

	while (lookahead >= _buffer.size() && this->tokenize())
		;

	if (lookahead >= _buffer.size()) {
		return eof_sentinel;
	}

	return _buffer[lookahead];
}

Token	Tokenizer::next() {
	Token token = this->peek();

	if (token.getType() != Token::EOF_TOKEN) {
		_buffer.pop_front();
	}
	
	return token;
}
