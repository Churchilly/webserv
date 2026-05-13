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

	private:
		Directive::Type	_type;
		std::size_t		_max_args;
		std::size_t		_min_args;
		bool       		_is_block;

		std::vector<std::string>	_args;
		std::vector<Directive*>	_children;

	public:
		Directive();
		Directive(Directive::Type type, std::size_t max_args, std::size_t min_args, bool is_block);
		
		Directive(const Directive& other);
		Directive& operator=(const Directive& other);

		Directive::Type					getType()     const;
		std::size_t						getMaxArgs()  const;
		std::size_t						getMinArgs()  const;
		const std::vector<std::string>&	getArgs()     const;
		const std::vector<Directive*>&	getChildren() const;

		bool	isBlock() const;

		void	addArg(const std::string& arg);
		void	addChild(Directive* child);

		bool	isValidArgs() const;
		~Directive();
	};

#endif
