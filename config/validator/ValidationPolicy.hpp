#ifndef VALIDATIONPOLICY_HPP
# define VALIDATIONPOLICY_HPP

# include "AValidationPolicy.hpp"

class AliasPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class AllowMethodsPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive);};
class AutoindexPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class CgiPassPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive);};
class ClientMaxBodySizePolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive);};
class ErrorPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive);};
class IndexPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class ListenPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class RedirectPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class RootPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class RoutePolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class ServerPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class StatusPolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class UploadEnablePolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };
class UploadStorePolicy : public AValidationPolicy { public: void	validateArgs(const Directive& directive); };

#endif
