#ifndef DIRECTIVE_HPP
# define DIRECTIVE_HPP

# include <cstddef>
# include <string>
# include <vector>

/*	AST node produced by the Parser. Structural rules (arg counts,
	allowed/required children) are enforced at parse time against the
	DirectiveSchema, so the node only carries what later stages consume. */
class Directive
{
	public:
		enum Type {
			UNKNOWN = 1 << 0,
			SERVER = 1 << 1,
			LISTEN = 1 << 2,
			ROUTE = 1 << 3,
			ALIAS = 1 << 4,
			INDEX = 1 << 5,
			AUTOINDEX = 1 << 6,
			ALLOW_METHODS = 1 << 7,
			CLIENT_MAX_BODY_SIZE = 1 << 8,
			CGI_PASS = 1 << 9,
			ERROR_BLOCK = 1 << 10,
			STATUS = 1 << 11,
			REDIRECT = 1 << 12,
			UPLOAD_ENABLE = 1 << 13,
			UPLOAD_STORE = 1 << 14,
			SERVER_NAME = 1 << 15,
			ROOT = 1 << 16
		};

		enum Kind { Unknown = 0, Block = 1, Root = 2, Simple = 3 };

	private:
		Type		_type;
		Kind		_kind;
		std::size_t	_line;

		std::vector<std::string>	_args;
		std::vector<Directive*>		_children;

		void	removeChildren();
		void	copyChildren(const std::vector<Directive*>& children);

	public:
		Directive();
		Directive(Type type, Kind kind, std::size_t line);
		Directive(const Directive& other);
		Directive&	operator=(const Directive& other);

		Directive::Type	getType()	const;
		Directive::Kind	getKind()	const;
		std::size_t		getLine()	const;

		const std::vector<std::string>&	getArgs()     const;
		const std::vector<Directive*>&	getChildren() const;

		bool	hasChildren() const;

		void	addArg(const std::string& arg);
		void	addChild(Directive* child);

		static std::string	typeName(Type type);

		~Directive();
	};

#endif
