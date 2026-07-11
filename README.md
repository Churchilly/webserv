# webserv

network in general
https://www.youtube.com/watch?v=qn4rw_gZ_0Q
https://www.youtube.com/watch?v=1EUJboWF-tc&t=110s
https://beej.us/guide/bgnet/html/
https://www.kwcsangli.in/uploads/Computer_Networking_A_Top-Down_Approach_Ross.pdf
UNIX Network Programming, Volume 1 (W. Richard Stevens) -> book
https://www.kegel.com/c10k.html

webserv specified
https://www.rfc-editor.org/rfc/pdfrfc/rfc1945.txt.pdf
https://datatracker.ietf.org/doc/html/rfc2068
https://datatracker.ietf.org/doc/html/rfc3875
https://en.wikipedia.org/wiki/List_of_HTTP_status_codes

article about http history
https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Evolution_of_HTTP

self notes
dont forget to add error code 418 [https://http.cat/status/418]


signal handling ref:
https://nginx.org/en/docs/control.html

checkout
https://github.com/aolarchive/ribs2


## notes for config
- Need server_name for virtual hosting 
-->(std::vector<std::string> _server_names;)
--> virtual hosting syntax: https://github.com/Churchilly/INCEPTION-FT/blob/main/srcs/services/nginx/conf/default.conf
- Config(const std::string conf); // implementation needed
- we can get the log file path from conf like nginx do. its up to u
-- > check Master::run first line
-- > check revized logger implementation