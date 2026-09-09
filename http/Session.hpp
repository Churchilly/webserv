#ifndef SESSION_HPP
# define SESSION_HPP

# include <string>
# include <set>
# include <map>

class Session
{
	public:
		static const int MAX_VISIT_COUNT = 1000000;

		static std::string createId(void);
		static int touch(const std::string &id);
		static bool isValid(const std::string &id);

	private:
		static std::set<std::string> _issued_ids;
		static std::map<std::string, int> _visit_counts;

		static std::string randomHex16(void);

		Session();
		Session(const Session&);
		Session& operator=(const Session&);
};

#endif
