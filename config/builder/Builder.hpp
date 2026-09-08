#ifndef BUILDER_HPP
# define BUILDER_HPP

#include "../parser/Directive.hpp"
#include "../Config.hpp"
#include "../../utils/Exception/BaseException.hpp"

class Builder
{
	private:
		Builder(const Builder& other);
		const Builder& operator=(const Builder& other);

		static bool	isValidIPv4(const std::string& str);
		static bool	toOnOff(const Directive* directive);
		static bool	hasRoute(const ServerConfig& server, const std::string& path);
		static std::size_t	parseBodySize(const Directive* directive);

		ServerConfig	buildServer(const Directive* directive);
		RouteConfig		buildRoute(const Directive* directive);
		void			addRoute(ServerConfig& server, const Directive* directive);

		void	applyListen(ServerConfig& server, const Directive* directive);
		void	applyClientMaxBodySize(ServerConfig& server, const Directive* directive);
		void	applyErrorBlock(ServerConfig& server, const Directive* directive);
		void	applyServerNames(ServerConfig& server, const Directive* directive);

		void	applyAlias(RouteConfig& route, const Directive* directive);
		void	applyIndex(RouteConfig& route, const Directive* directive);
		void	applyAutoindex(RouteConfig& route, const Directive* directive);
		void	applyAllowMethods(RouteConfig& route, const Directive* directive);
		void	applyRedirect(RouteConfig& route, const Directive* directive);
		void	applyCgiPass(RouteConfig& route, const Directive* directive);
		void	applyUploadEnable(RouteConfig& route, const Directive* directive);
		void	applyUploadStore(RouteConfig& route, const Directive* directive);
		void	applyClientMaxBodySize(RouteConfig& route, const Directive* directive);

	public:
		Builder();
		Config	build(Directive *root);

		~Builder();

		class BuilderException : public BaseException {
			public:
				BuilderException(const std::string& msg, std::size_t line)
					: BaseException(msg, line) {}
				~BuilderException() throw() {}
		};
};

#endif
