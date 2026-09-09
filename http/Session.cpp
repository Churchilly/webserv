#include "Session.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sstream>
#include <iomanip>
#include <stdexcept>

std::set<std::string> Session::_issued_ids;
std::map<std::string, int> Session::_visit_counts;

std::string Session::randomHex16(void)
{
	unsigned char buf[16];

	int fd = open("/dev/urandom", O_RDONLY);
	if (fd == -1)
		throw std::runtime_error("cannot open /dev/urandom");

	ssize_t total = 0;
	while (total < static_cast<ssize_t>(sizeof(buf)))
	{
		ssize_t r = read(fd, buf + total, sizeof(buf) - total);
		if (r <= 0)
		{
			close(fd);
			throw std::runtime_error("failed to read /dev/urandom");
		}
		total += r;
	}
	close(fd);

	std::stringstream ss;
	ss << std::hex << std::setfill('0');
	for (std::size_t i = 0; i < sizeof(buf); ++i)
		ss << std::setw(2) << static_cast<int>(buf[i]);
	return ss.str();
}

std::string Session::createId(void)
{
	std::string id;

	do
	{
		id = randomHex16();
	} while (_issued_ids.find(id) != _issued_ids.end());

	_issued_ids.insert(id);
	return id;
}

bool Session::isValid(const std::string &id)
{
	return _issued_ids.find(id) != _issued_ids.end();
}

int Session::touch(const std::string &id)
{
	std::map<std::string, int>::iterator it = _visit_counts.find(id);
	if (it == _visit_counts.end())
	{
		_visit_counts[id] = 1;
		return 1;
	}
	if (it->second < MAX_VISIT_COUNT)
		++it->second;
	return it->second;
}
