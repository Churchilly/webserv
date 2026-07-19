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
-Subject says:
 "Directory where the requested file should be located (e.g., if URL /kapouet
is rooted to /tmp/www, URL /kapouet/pouic/toto/pouet will search for
/tmp/www/pouic/toto/pouet)."
!so i we might need to add root directive

- server_names not parsed.