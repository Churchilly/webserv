#ifndef DIRECTIVE_HPP
# define DIRECTIVE_HPP

# include <cstddef>
# include <string>
# include <vector>

class Directive
{
	public:
		enum Type {
			ROOT,
			SERVER,
			LISTEN,
			ROUTE,
			ALIAS,
			INDEX,
			AUTOINDEX,
			ALLOW_METHODS,
			CLIENT_MAX_BODY_SIZE,
			CGI_PASS,
			ERROR_BLOCK,
			ERROR_ENTRY,
			REDIRECT,
			UPLOAD_ENABLE,
			UPLOAD_STORE,
			UNKNOWN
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
