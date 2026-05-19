#ifndef DIRECTIVE_HPP
# define DIRECTIVE_HPP

# include <cstddef>
# include <string>
# include <vector>

class Directive
{
	public:
		enum Type {
			ROOT = 1 << 0,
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
			UNKNOWN = 1 << 15
			};

		enum Kind { Simple = 0, Block = 1, Root = 2 };

	private:
		Directive::Type	_type;
		std::size_t		_max_args;
		std::size_t		_min_args;
		std::size_t		_line;
		Directive::Kind	_kind;

		std::vector<std::string>	_args;
		std::vector<Directive*>	_children;


		void	removeChildren();
		void	copyChildren(const std::vector<Directive*>&	_children);

	public:
		Directive();
		Directive(Directive::Type type, std::size_t min_args, std::size_t max_args, size_t line, Directive::Kind kind);

		Directive(const Directive& other);
		Directive(const Directive& prototype, size_t line);
		Directive& operator=(const Directive& other);

		Directive::Type					getType()		const;
		Directive::Kind					getKind()		const;

		static std::string				typeName(Directive::Type type);
		
		std::size_t						getMaxArgs()	const;
		std::size_t						getMinArgs()	const;
		std::size_t						getLine()		const;
		
		const std::vector<std::string>&	getArgs()     const;
		const std::vector<Directive*>&	getChildren() const;

		bool	hasChildren() const;
		bool	hasValidArgCount() const;
		void	addArg(const std::string& arg);
		void	addChild(Directive* child);
		
		~Directive();
	};

#endif
