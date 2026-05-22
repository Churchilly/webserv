#ifndef ROUTEBUILDER_HPP
# define ROUTEBUILDER_HPP

# include "../RouteConfig.hpp"
# include "../parser/Directive.hpp"

class RouteBuilder
{
	private:
		RouteConfig	_route;

		void	applyAlias(const Directive* directive);
		void	applyIndex(const Directive* directive);
		void	applyAutoindex(const Directive* directive);
		void	applyAllowMethods(const Directive* directive);
		void	applyRedirect(const Directive* directive);
		void	applyCgiPass(const Directive* directive);
		void	applyUploadEnable(const Directive* directive);
		void	applyUploadStore(const Directive* directive);

		RouteBuilder(const RouteBuilder& other);
		RouteBuilder&	operator=(const RouteBuilder& other);

	public:
		RouteBuilder();
		~RouteBuilder();

		RouteConfig	build(const Directive* directive);
};

#endif
