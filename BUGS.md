# webserv — Kod İnceleme Raporu

**Tarih:** 2026-09-07
**İncelenen sürüm:** `main` @ `6b0857b`
**Kapsam:** `core/`, `http/`, `config/`, `utils/`, `Makefile`, testler

Bulguların çoğu çalışan sunucu üzerinde canlı olarak doğrulandı (`[DOĞRULANDI]` etiketi).
Doğrulama için kullanılan config: 127.0.0.1:8099, `client_max_body_size 200`, alias'lı bir
statik route, bir upload route'u ve bir `.py` CGI route'u.

**Özet:** 4 kritik, 6 yüksek, 20 orta, 16 düşük seviye bulgu.

---

## KRİTİK

### K1 — `readLine()` devam noktası hatası: CR baytında bölünen istekler bozuluyor / bağlantı kilitleniyor
**Dosya:** `http/Request.cpp:154-213` (özellikle `163`)

`readLine()` bir satırı tamamlayamayınca kaç bayt taradığını `header_search_offset`'e
yazıp geri dönüyor. Sonraki çağrıda dış döngü chunk'ları atlarken `curr_offset`'i doğru
azaltıyor, **ama iç döngü `it->offset`'ten başlıyor** — `it->offset + curr_offset`'ten
değil. Yani chunk'ın ortasından devam edilmesi gereken durumda o chunk baştan yeniden
taranıyor ve `scanned` sayacı şişiyor.

Bu durum `saw_cr` ile biten okumalarda tetikleniyor: tampon tek başına bir `\r` ile
bitiyorsa `header_search_offset = resume_offset + scanned - 1` chunk'ın **ortasına**
işaret ediyor. Sonuçta `total_scanned` yanlış hesaplanıyor, `line` içine CRLF de dahil
ediliyor ve `consumeInput()` mevcut olandan fazla bayt tüketmeye çalışıyor.

```cpp
// mevcut
for (std::size_t i = it->offset; i < it->data.size(); ++i)
// olması gereken
for (std::size_t i = it->offset + curr_offset; i < it->data.size(); ++i)
// (ve bu chunk'a girildikten sonra curr_offset = 0)
```

**[DOĞRULANDI]** TCP segmenti tam CR üzerinde bölündüğünde:

| Gönderim | Sonuç |
|---|---|
| `"GET / HTTP/1.1\r"` + `"\nHost: localhost\r\n\r\n"` | **505 HTTP Version Not Supported** |
| `"GET / HTTP/1.1\r\nHost: localhost\r"` + `"\n\r\n"` | **Yanıt yok — bağlantı sonsuza kadar asılı kalıyor** |
| `"GET / HTTP/1."` + `"1\r\nHost: ...\r\n\r\n"` (kontrol) | 200 OK |

Bu, yavaş/parçalı gönderen her istemcide rastgele patlar. Zaman aşımı da olmadığı için
(bkz. K4) asılı kalan bağlantı slot'u kalıcı olarak tüketir.

---

### K2 — `client_max_body_size` 64 KB üstü gövdelerde hiç uygulanmıyor
**Dosya:** `http/Response.cpp:447-455`

```cpp
std::size_t payload_size;
struct ::stat st;
if (_request->isBodyOnDisk())
    payload_size = ::stat(_request->getBodyFilePath().c_str(), &st);  // ← dönüş 0 / -1
else
    payload_size = _request->getBody().length();
if (payload_size > _config->getClientMaxBodySize())
    throw HTTP::Exception(HTTP::StatusCodes::PAYLOAD_TOO_LARGE);
```

`::stat()` boyutu değil **başarı kodunu** döndürüyor. Başarılıysa `payload_size = 0`
olduğundan limit kontrolü her zaman geçiyor; başarısızsa `-1` → `SIZE_MAX` olup her
zaman 413 dönüyor. `st.st_size` kullanılmalı.

Gövde 64 KB'ı (`Limits::MAX_BODY_IN_MEMORY`) geçtiğinde diske alındığı için, limitin
gerçekten önem taşıdığı tam durumda kontrol devre dışı kalıyor.

**[DOĞRULANDI]** `client_max_body_size 200` iken:
- 500 baytlık POST (bellekte) → 413 ✔
- **100.000 baytlık POST (diskte) → 201 Created**, dosya diske yazıldı ✘

Not: `getBodyLength()` (`Response.cpp:699`) aynı işi doğru yapıyor; burada da o
kullanılabilir.

---

### K3 — `accept()` hata verdiğinde worker %100 CPU'da dönüyor
**Dosya:** `core/Server.cpp:233-250`

```cpp
int client_fd = listener->acceptConnection(&client_addr, &client_len);
if (client_fd == -1) return;   // ← geri çekilme (backoff) yok
```

Dinleyen soket seviye tetiklemeli (`EPOLLIN | EPOLLEXCLUSIVE`) kayıtlı. `accept()`
`EMFILE`/`ENFILE` ile başarısız olursa bağlantı kuyrukta kalmaya devam eder, `epoll_wait`
her turda anında geri döner ve döngü sonsuza kadar dolanır.

**[DOĞRULANDI]** `ulimit -n 64` ile başlatılan sunucuya 200 bağlantı açıldığında bir
worker 3 saniyede 301 tick harcadı (**~%100 CPU**) ve bağlantılar kapanana kadar öyle kaldı.

Standart çözüm: `EMFILE` durumunda önceden ayrılmış bir yedek fd'yi kapatıp `accept` +
`close` yapmak, ya da dinleyiciyi geçici olarak epoll'dan çıkarmak / kısa bir geri
çekilme uygulamak. En azından `errno`'ya göre ayrım yapılmalı.

İlgili: kapasite dolduğunda (`_free_clients.empty()`) bağlantı sessizce `close()`
ediliyor — 503 dönmek daha doğru olurdu.

---

### K4 — İstek/boşta kalma zaman aşımı yok (slowloris)
**Dosyalar:** `core/ServerClient.hpp:22`, `core/Server.cpp:104-174`

`ServerClient::_last_activity_time` alanı tanımlı ama **hiç initialize edilmiyor ve hiç
okunmuyor**. Yalnızca CGI için zaman aşımı var (`CGI_TIMEOUT_SECONDS`). `408 Request
Timeout` status kodu tanımlı ama hiçbir yerde üretilmiyor.

**[DOĞRULANDI]**
- Bağlantı açılıp hiç veri gönderilmedi → 30 sn sonra hâlâ açık.
- Yarım istek gönderilip beklendi (`"GET / HTTP/1.1\r\nHost: localhost\r\n"`) → 15 sn+ açık.

Worker başına 4096 slot olduğundan, tek bir istemci birkaç bin boş bağlantıyla worker'ı
tamamen doldurabilir. K1'deki asılı kalma da bu yüzden kalıcı hale geliyor.

---

## YÜKSEK

### Y1 — Pipeline'lanmış istekler sessizce düşüyor
**Dosya:** `http/Request.cpp:685-688`, `core/ServerClient.cpp:24-29`

Yanıt tamamlanınca `resetKeepAlive()` → `Request::clear()` çağrılıyor ve `clear()`
`input_chunks.clear()` ile **henüz ayrıştırılmamış baytları da siliyor**. Aynı pakette
gelen ikinci istek yok oluyor; istemci yanıt beklerken kilitleniyor.

**[DOĞRULANDI]** Tek `send()` ile iki tam `GET` gönderildi → yalnızca bir yanıt geldi,
ardından zaman aşımı.

Düzeltme: yanıt bittikten sonra kalan tamponu koruyup yeni istek olarak ayrıştırmaya
devam etmek (ve keep-alive'da tekrar `parse()` tetiklemek).

### Y2 — Autoindex'te HTML enjeksiyonu (XSS)
**Dosya:** `http/Response.cpp:259-293`

Hem dizin girdisi adları hem de istek URI'si hiçbir kaçış işlemi olmadan HTML'e
gömülüyor (`html << name`, `html << uri`).

**[DOĞRULANDI]** Adı `<script>alert(1)</script>` olan bir dizinle:
```html
<li><a href="/<script>alert(1)<"><script>alert(1)<</a></li>
```
URI de `<title>Index of ...</title>` içine yansıtıldığından, autoindex açık bir dizine
hazırlanmış bir yol ile yansımalı XSS (reflected XSS) de mümkün.

Ayrıca: `.` ve `..` listeleniyor, `href` değerleri URL-encode edilmiyor ve açılış
`<body>` etiketi yok (`</body>` var).

### Y3 — TRACE, `allow_methods` kontrolünü tamamen atlıyor (XST)
**Dosya:** `http/Response.cpp:424-428`

TRACE, `matchRoute()`/`isMethodAllowed()` çağrılmadan **önce** işleniyor:

```cpp
if (_request->getMethod() == "TRACE") { handleTrace(); return; }
const RouteConfig *route = _config->matchRoute(uri);
if (!route->isMethodAllowed(...)) ...
```

**[DOĞRULANDI]** Route yalnızca `GET DELETE` izin verirken TRACE 200 döndü ve `Cookie`
başlığını olduğu gibi geri yansıttı. Ek olarak `RouteConfig::isMethodAllowed()`
(`config/RouteConfig.cpp:311-317`) `allow_methods` yazılmadığında TRACE'i **varsayılan
olarak açık** bırakıyor. Kendi kaynak yorumunuz da ("TRACE disabled in production, XST")
bunun kapalı olmasını öngörüyor.

### Y4 — Özel hata sayfaları protokol hatalarında hiç kullanılmıyor
**Dosya:** `core/Server.cpp:140-153`

```cpp
if (client->getResponse().isComplete())
    client->getResponse().init(&(client->getRequest()), client->getActiveConfig());
client->getResponse().buildErrorResponse(e.getCode());
```

Ayrıştırıcı hatası atıldığında yanıt durumu `RESPONSE_INIT`'tir (yeni bağlantıda ya da
`resetKeepAlive()` sonrasında), dolayısıyla `isComplete()` false → `init()` çağrılmıyor →
`_config == NULL`. `buildErrorResponse()` de `if (_config)` ile korunduğu için özel sayfa
aranmıyor.

**[DOĞRULANDI]** `error { status 400 .../400.html; status 404 .../404.html; }` config'i ile:
- `/nope` → **CUSTOM 404** ✔ (process içinden atılan hata)
- bozuk başlık → **varsayılan 400 sayfası** ✘

400/413/414/431/501/505'in hiçbiri özel sayfa alamıyor. Ayrıca `buildErrorResponse`'un
404 dalı `determineKeepAlive()` çağırıyor; bu `_request`'i dereference eder — `_request`
NULL kalabildiği için burası aynı zamanda gizli bir NULL dereference riski.

### Y5 — `spawnWorkers()` içinde aktif istisna yokken `throw;` → `std::terminate()`
**Dosya:** `core/Master.cpp:49-59`

```cpp
if (pid < 0) {
    ...
    while (waitpid(-1, &status, 0) > 0) {}
    throw ;      // ← aktif istisna yok
}
```

`fork()` başarısız olduğunda (fd/proses limiti) yeniden fırlatma yapılacak bir istisna
olmadığı için `std::terminate()` → `abort()` çalışır; master, sinyal işleyicilerini ve
düzgün kapanışı atlayarak core dump ile ölür. `throw std::runtime_error(...)` olmalı.

### Y6 — HTTP dışı istisnalar olay döngüsünden kaçıyor, worker'ı öldürüyor
**Dosya:** `core/Server.cpp:130-160`

`try/catch` yalnızca `SOCKET_CLIENT` dalını sarıyor ve yalnızca `HTTP::Exception`
yakalıyor. Aşağıdakiler yakalanmıyor ve `up()`'tan çıkıp worker'ı (ve o worker'daki
**tüm** bağlantıları) düşürüyor:

- `Session::randomHex16()` → `/dev/urandom` açılamazsa `std::runtime_error`
  (`http/Session.cpp:17-19`). fd tükenmesi durumunda tam olarak bu olur — yani K3/K4 ile
  zincirlenerek çöküşe dönüşür.
- `handleNewConnection()` → `addToEpoll()` → `std::runtime_error` (try dışında).
- `checkCgiTimeouts()` → `modifyEpoll()` → `std::runtime_error` (try dışında).
- `SOCKET_CGI` dalının hiç koruması yok.

`up()` istisnayla çıkarsa `_pending_free` listesindeki `ServerClient*`'lar `down()`
tarafından silinmediği için ayrıca sızıyor (`core/Server.cpp:209-230`).

---

## ORTA

### O1 — HEAD desteklenmiyor
`http/Request.cpp:246-255` — `validateMethod()` GET/POST/DELETE/PUT/OPTIONS/TRACE kabul
ediyor, **HEAD yok**. **[DOĞRULANDI]** `HEAD /` → 405. Başlıktaki yorum HEAD'in
desteklendiğini söylüyor; `curl -I` ve çoğu sağlık kontrolü bununla kırılır.

### O2 — Bilinmeyen metot 405 dönüyor, 501 dönmeli; `Allow` başlığı yok
`http/Request.cpp:254` — RFC 7231'e göre tanınmayan metot **501 Not Implemented**.
**[DOĞRULANDI]** `FOO / HTTP/1.1` → 405. Ayrıca hiçbir 405 yanıtında zorunlu `Allow`
başlığı yok.

### O3 — `Host` başlığı olmayan HTTP/1.1 isteği reddedilmiyor
RFC 7230 §5.4 bunun için 400 zorunlu kılıyor. **[DOĞRULANDI]** `GET / HTTP/1.1\r\n\r\n`
→ 200 OK. `ServerClient::assignActiveConfig()` boş Host'ta sessizce ilk sunucuya düşüyor.

### O4 — URI yüzde kodlaması (percent-decoding) hiç çözülmüyor
`http/Request.cpp:265-284` — `parseURI()` yalnızca fragment ve query ayırıyor.
**[DOĞRULANDI]** `/hello%2Etxt` → 404 (dosya mevcut). Boşluk veya UTF-8 içeren tüm dosya
adları erişilemez durumda. (Decode eklenirken decode **sonrası** `..` kontrolü şart.)

### O5 — `Transfer-Encoding` değeri büyük/küçük harfe duyarlı
`http/Request.cpp:384` — `te->second == "chunked"` tam eşleşme arıyor. **[DOĞRULANDI]**
`Transfer-Encoding: Chunked` → 501. Transfer-coding adları RFC'ye göre harf duyarsızdır.

### O6 — CGI `Status:` başlığı yok sayılıyor
`http/Response.cpp:891-908` — `finishCgi()` tüm CGI başlıklarını olduğu gibi kopyalıyor
ve durumu her zaman 200 yapıyor. **[DOĞRULANDI]** `Status: 404 Not Found` üreten script:
```
HTTP/1.1 200 OK
...
Status: 404 Not Found      ← durum satırı yerine düz başlık olarak gitti
```
RFC 3875 §6.3.3 gereği `Status:` durum satırına dönüştürülmeli ve yanıttan çıkarılmalı.
Aynı şekilde CGI'ın `Location:` başlığı da yönlendirmeye çevrilmiyor.

### O7 — `PATH_INFO` yanlış
`http/Response.cpp:742` — `PATH_INFO` olarak tüm istek yolu veriliyor:
```cpp
pushKeyValue(env_list, "PATH_INFO", req->getPath());   // this->_path_info olmalı
```
`SCRIPT_NAME` doğru hesaplanıyor (`738-740`), ama `_path_info` alanı env'e hiç girmiyor.
`/cgi/x.py/foo/bar` için PATH_INFO `/foo/bar` olmalıyken `/cgi/x.py/foo/bar` gidiyor.

### O8 — `finishCgi()` içinde bloklayıcı `waitpid`
`http/Response.cpp:854` — `waitpid(pid, &status, 0)` (WNOHANG yok). stdout'unu kapatıp
çalışmaya devam eden bir CGI süreci worker'ın tamamını süresiz bloklar. Konu (subject)
bloklayıcı çağrıları yasaklıyor. Zaman aşımı yolu (`abortCgi`) da SIGKILL sonrası
bloklayıcı `waitpid` yapıyor — orada pratikte kısa, ama aynı desen.

### O9 — Sabit 1 MB gövde limiti config'i eziyor
`http/Request.hpp:68` `MAX_BODY_SIZE = 1048576` ile `ServerConfig` varsayılanı
10.000.000 çelişiyor. Ayrıştırıcı limiti önce çalıştığı için 1 MB üstü hiçbir yükleme
mümkün değil — `client_max_body_size` daha büyük yazılsa bile. Bu sabit config'ten
türetilmeli (ya da en azından maksimum `client_max_body_size` değerine göre ayarlanmalı).

### O10 — Oturum durumu (session) worker'lar arasında paylaşılmıyor
`http/Session.cpp` — `_issued_ids` ve `_visit_counts` process-local `static`. 4 worker
`fork()` sonrası **birbirinden bağımsız** kopyalar tutuyor; aynı istemcinin ardışık
istekleri farklı worker'a düştüğünde `X-Visit-Count` sıfırlanıyor / tutarsızlaşıyor.
Ek olarak:
- İki map de **sınırsız büyüyor** (TTL/temizlik yok) → uzun süreli bellek sızıntısı.
- `Session::touch()` istemciden gelen **herhangi bir** cookie değeri için kayıt açıyor →
  saldırgan sınırsız kayıt üretebilir (bellek DoS) ve session fixation mümkün.
- Her yeni id için `/dev/urandom` yeniden açılıyor (Y6'daki çökme kaynağı).

### O11 — `index` dosyası yoksa autoindex'e düşülmüyor
`http/Response.cpp:497-512` — `index` tanımlıysa ve dosya yoksa doğrudan 404; `autoindex on`
olsa bile listeleme yapılmıyor. **[DOĞRULANDI]** nginx bu durumda autoindex'e düşer.

### O12 — `readCgiOutput()` okuma hatasını EOF sanıyor
`http/Response.cpp:181-191` — `read()` negatif dönerse (`EAGAIN` dahil) `true` (bitti)
dönüyor. Sonuç: CGI çıktısı sessizce kırpılıp 200 ile gönderilebiliyor. `n < 0` ayrı ele
alınmalı (`EAGAIN`/`EINTR` → devam, gerçek hata → 502).

### O13 — `root` direktifi yok; alias'sız route'lar `./html`e sabitlenmiş
`http/Response.cpp:38` — `return std::string("./html") + uri;` Config'de `root` diye bir
direktif kayıtlı değil (`DirectiveRegistry.cpp`), ama `Directive::ROOT` enum'da duruyor.
`alias` yazılmayan her route, config ne derse desin çalışma dizinine göreli `./html`
altına düşüyor. README de bu eksiği not etmiş.

### O14 — Dizin URL'i sonuna `/` eklenerek yönlendirilmiyor
`/sub` isteği 301 ile `/sub/`e yönlendirilmeden doğrudan içerik döndürüyor
**[DOĞRULANDI]**; sayfa içindeki göreli bağlantılar bir seviye yukarıyı işaret ediyor.

### O15 — Absolute-form istek hedefi reddediliyor
`http/Request.cpp:282` — `path[0] != '/'` → 400. **[DOĞRULANDI]**
`GET http://localhost:8099/ HTTP/1.1` → 400. RFC 7230 §5.3.2 sunucuların absolute-form'u
kabul etmesini **zorunlu** kılıyor; `Request.hpp` yorumu da desteklendiğini iddia ediyor.

### O16 — Statik dosya gönderiminde `_file_size` kullanılmıyor
`http/Response.cpp:557-583` — `Content-Length` `stat` anındaki boyuttan üretiliyor ama
gönderim EOF'a kadar sürüyor. Dosya arada büyürse fazladan bayt gidiyor ve keep-alive
akışı bozuluyor (response smuggling'e benzer desenkronizasyon). Okuma `_file_size` ile
sınırlanmalı, kısalma durumunda bağlantı kapatılmalı.

### O17 — Dosya sistemi hatalarının HTTP koduna eşlenmesi kaba
- `handleGet` (`Response.cpp:195-197`): `open()` hatası her zaman **500** — `EACCES` için
  403, yarış durumunda 404 olmalı.
- `handleDelete` (`210-213`): `unlink()` hatası her zaman **403** — `ENOENT` için 404,
  `EISDIR`/`ENOTEMPTY` için farklı davranış gerekir.
- `serveAutoindex` (`261-263`): `opendir` hatası her zaman 403.

### O18 — Log rotasyonu (SIGUSR1) worker'lara ulaşmıyor
`utils/Logger/Logger.cpp` + `core/Master.cpp:74` — `Logger::init()` `fork()`'tan **önce**
çağrılıyor, worker'lar açık `ofstream`'i miras alıyor. SIGUSR1 yalnızca master'da
`reopen()` çalıştırıyor (worker'lar `SIG_IGN` yapıyor), yani 4 worker eski (silinmiş)
dosyaya yazmaya devam ediyor. Logların neredeyse tamamını worker'lar üretiyor.

### O19 — Sinyal işleyicileri async-signal-safe olmayan işler yapıyor
`core/Signal.cpp:20-32` — `handlerMaster()` içinde `std::cout`, `Logger::reopen()`
(`ofstream` açma/kapama) ve `Master::forwardSignalToWorkers()` (`std::vector` gezme)
çağrılıyor. İşleyicide yalnızca `volatile sig_atomic_t` bayrağı set edilip iş ana döngüye
bırakılmalı. Ayrıca `std::signal` glibc'de `SA_RESTART` ile kuruluyor; `Master::run()`
içindeki bloklayıcı `waitpid` bu yüzden EINTR ile dönmüyor — kapanış yalnızca worker'lar
öldüğü için çalışıyor, bu kırılgan bir bağımlılık.

### O20 — cgi_pass eşleşmeyince script kaynağı olduğu gibi servis ediliyor
`http/Response.cpp:544-547` (yorum: *"if cgi options arent written just give the source
code like nginx XD"*). Bir route'ta `.php` için `cgi_pass` tanımlı değilse `.php`
dosyasının içeriği düz metin olarak dönüyor — kaynak kodu / kimlik bilgisi sızıntısı.
En azından `application/octet-stream` yerine 403 tercih edilmeli.

---

## DÜŞÜK / HİJYEN

| # | Bulgu | Konum |
|---|---|---|
| D1 | Her istekte debug çıktısı: `std::cout << "my current method is: "` | `http/Response.cpp:422` |
| D2 | Hata sayfası başlığında boşluk eksik → `404Not Found` **[DOĞRULANDI]** | `http/Response.cpp:650,652` |
| D3 | `nameForUpload()` ölü kod **ve** hatalı: `ss.str(path)` yazma imlecini sıfırlamadığı için `ss << suffix` dosya adının başını ezer (`/up/a.txt` + 100 → `100a.txt`). Tek aktif `-Wextra` uyarısı da bu. | `http/Response.cpp:113-143` |
| D4 | `WorkerExitException::what()` `NULL` döndürüyor — yazdırılırsa UB | `core/Server.hpp:53` |
| D5 | Yüklemeler mevcut dosyayı sessizce eziyor (`O_TRUNC`), ad çakışması yönetimi yok, ad yalnızca URI'nin son parçasından alınıyor (`Content-Disposition` yok, multipart parse yok) | `http/Response.cpp:222-257` |
| D6 | `_last_activity_time` initialize edilmiyor ve hiç okunmuyor | `core/ServerClient.hpp:22` |
| D7 | `MAX_CONNECTIONS` makrosu tanımlı ama kullanılmıyor; 4096 iki yerde elle yazılmış | `core/Server.hpp:12`, `Server.cpp:93-95` |
| D8 | Worker başına 4096 `ServerClient` önceden ayrılıyor → boşta **~40 MB/worker, toplam ~160 MB RSS** (ölçüldü) | `core/Server.cpp:93-95` |
| D9 | `struct sockaddr_in` `memset`'lenmiyor (`sin_zero` çöp) | `core/ServerListener.cpp:47-52` |
| D10 | İkinci `pipe2()` başarısız olursa ilk pipe'ın 2 fd'si sızıyor | `http/Response.cpp:790-791` |
| D11 | CGI gövde dosyası `open()` dönüşü kontrol edilmiyor → gövde sessizce boş kalır | `http/Response.cpp:530-535` |
| D12 | `writeCgiBody()` `write()` hatasını (EPIPE) yok sayıyor; `writeBodyTo()` de dönüş değerlerini kontrol etmiyor (kısmi yazma → bozuk yükleme) | `http/Response.cpp:169-179`, `146-167` |
| D13 | `translateURI()` içinde ".." her yerde reddediliyor → `a..b.txt` gibi meşru adlar 403 | `http/Response.cpp:23-24` |
| D14 | `listen` yalnızca `IP:port` kabul ediyor; hostname yok, IPv6 yok, `inet_addr()` dönüşü kontrol edilmiyor | `config/builder/Builder.cpp:120-151`, `core/ServerListener.cpp:51` |
| D15 | Aynı `ip:port` + aynı `server_name` çakışması tespit edilmiyor; ikinci sunucu sessizce erişilemez oluyor | `config/builder/Builder.cpp` |
| D16 | `Response` kopya ctor/atama gövdesi bozuk (üyelerin çoğu initialize edilmiyor); private olduğu için şimdilik zararsız | `http/Response.cpp:17-18` |
| D17 | `CGI.cpp` boş, `CGI.hpp` gövdesiz bir sınıf tanımlıyor; ikisi de hâlâ derlemede | `CGI.cpp`, `CGI.hpp`, `Makefile` |
| D18 | Derlenmiş `webserv` ve `cgi_tester` (4 MB) binary'leri ile `logs/*.log` git'te takip ediliyor; `make fclean` takip edilen `logs/`i siliyor; kökte yanlışlıkla oluşmuş boş `git` adlı dosya var | repo geneli |
| D19 | `-Werror` kapalı (`Makefile:2`); şu an tek uyarı D3 | `Makefile` |
| D20 | HTTP katmanı için **hiç test yok**. 62 config testi geçiyor (`test_parser_kit` 28, `test_builder_kit` 34); bu raporun kritik bulgularının tamamı test edilmeyen katmanda | `tests/` |

---

## Önerilen düzeltme sırası

1. **K1** (`readLine` devam ofseti) — tek satırlık düzeltme, en yüksek etki: rastgele
   bozuk yanıt ve kalıcı kilitlenme.
2. **K2** (`::stat` yerine `st.st_size`) — tek satır, güvenlik limitini geri getirir.
3. **K4 + K3** — istemci zaman aşımı ve `accept()` hata yönetimi; ikisi birlikte DoS
   yüzeyini kapatır.
4. **Y1** (pipeline tamponu), **Y4** (`init()`'i her hatada çağır), **Y6** (olay
   döngüsünde `catch (const std::exception&)`).
5. **Y2** (HTML escape), **Y3** (TRACE'i route kontrolünün arkasına al / varsayılan kapat).
6. Orta seviye HTTP uyumluluk kümesi: O1–O5, O6–O7 (CGI), O9.

---

## Testler

Bu rapordaki bulgular için iki test paketi eklendi. **Her test doğru davranışı iddia
eder**; bugün `[F]` veren her test ilgili bulgunun ispatıdır, hata düzeltilince `[+]`
olmalıdır. Yani bu paketler aynı zamanda regresyon takımıdır.

```sh
make                       # once sunucuyu derle
cd tests && make run-bugs        # her iki paket (~60 sn)
cd tests && make run-bugs-quick  # yavas testler haric (~10 sn)
```

Tek tek çalıştırmak için:

```sh
cd tests && make test_request_kit && cd .. && ./tests/test_request_kit
python3 tests/integration/webserv_it.py            # tumu
python3 tests/integration/webserv_it.py --quick    # yavas testler haric
python3 tests/integration/webserv_it.py -k K1      # sadece K1 testleri
```

### 1. `tests/http/test_request_kit.cpp` — ayrıştırıcı birim testleri

`HTTP::Request`'i doğrudan besler; soket gerektirmez, `-Werror` ile derlenir.
**Şu an: 7 geçiyor (6 kontrol + `bug_O4_encoded_traversal...`), 14 hata ispat testi
başarısız.**

`bug_K1_every_split_position_parses_identically` genelleştirilmiş ispattır: aynı isteği
her olası noktadan ikiye bölüp besler ve bozulan ofsetleri raporlar — çıktısı
`bozulan bolme ofsetleri (2 adet): 25, 42`, yani tam olarak iki CR baytının konumu.

### 2. `tests/integration/webserv_it.py` — uçtan uca testler

Geçici bir docroot + config üretir, gerçek `./webserv` binary'sini başlatır, ham soketle
konuşur. Yalnızca Python 3 stdlib kullanır.
**Şu an: 9 geçiyor (kontrol testleri + `bug_K2_..._small_body`, `bug_Y4_..._on_413`,
`bug_O7_cgi_script_name...`), 27 hata ispat testi başarısız.**

Öne çıkan çıktılar:

```
[F] bug_K1_all_split_positions_behave_identically
      su bolme ofsetlerinde 200 disi sonuc: 15(505), 32(400), 51(None)
[F] bug_K2_body_limit_enforced_for_on_disk_body
      client_max_body_size 200 iken 100 KB govde 201 dondu; dosya YAZILDI
[F] bug_K3_accept_failure_does_not_spin
      accept() basarisizken worker mesgul dongude: pid 39006 ~%91 CPU,
      pid 39007 ~%98 CPU, pid 39008 ~%81 CPU
[F] bug_K4_partial_request_times_out
      yarim istek 20 sn boyunca tutuldu; 408 de gelmedi, kapanma da yok (slowloris)
[F] bug_Y2_autoindex_escapes_entry_names
      dosya adi kacisilmadan gomuldu: '...<a href="/listing/<img src=x onerror=alert(1)>.txt">...'
```

### Bulgu → test eşlemesi

| Bulgu | Birim testi (`test_request_kit`) | Entegrasyon testi (`webserv_it.py`) |
|---|---|---|
| K1 | `bug_K1_request_line_split_at_cr`, `bug_K1_header_line_split_at_cr`, `bug_K1_every_split_position_parses_identically`, `bug_K1_chunked_body_split_at_cr` | `bug_K1_request_line_split_at_cr`, `bug_K1_header_split_at_cr_does_not_hang`, `bug_K1_all_split_positions_behave_identically` |
| K2 | — | `bug_K2_body_limit_enforced_for_on_disk_body` (+ kontrol: `..._for_small_body`) |
| K3 | — | `bug_K3_accept_failure_does_not_spin` (kendi sunucusunu `RLIMIT_NOFILE=64` ile başlatır, `/proc/<pid>/stat` üzerinden CPU ölçer) |
| K4 | — | `bug_K4_idle_connection_is_closed`, `bug_K4_partial_request_times_out` |
| Y1 | `bug_Y1_clear_keeps_pipelined_bytes` | `bug_Y1_pipelined_requests_both_answered` |
| Y2 | — | `bug_Y2_autoindex_escapes_entry_names`, `bug_Y2_autoindex_escapes_uri`, `bug_Y2_autoindex_has_body_tag` |
| Y3 | — | `bug_Y3_trace_respects_allow_methods`, `bug_Y3_trace_does_not_reflect_cookie` |
| Y4 | — | `bug_Y4_custom_error_page_on_parse_error` (+ kontrol: `ok_custom_error_page_on_404`) |
| O1 | `bug_O1_head_is_supported` | `bug_O1_head_is_supported` |
| O2 | `bug_O2_unknown_method_is_501_not_405` | `bug_O2_unknown_method_is_501`, `bug_O2_405_carries_allow_header` |
| O3 | `bug_O3_http11_without_host_is_400`, `bug_O3_http11_with_empty_host_is_400` | `bug_O3_missing_host_is_400` |
| O4 | `bug_O4_percent_encoding_is_decoded`, `bug_O4_percent_encoded_space_is_decoded`, `bug_O4_encoded_traversal_is_rejected_after_decoding` | `bug_O4_percent_encoded_path_resolves`, `bug_O4_percent_encoded_space_resolves` |
| O5 | `bug_O5_transfer_encoding_is_case_insensitive`, `bug_O5_transfer_encoding_allows_ows` | — |
| O6 | — | `bug_O6_cgi_status_header_sets_status_line` |
| O7 | — | `bug_O7_cgi_path_info_is_the_suffix` |
| O11 | — | `bug_O11_missing_index_falls_back_to_autoindex` |
| O14 | — | `bug_O14_directory_without_slash_redirects` |
| O15 | `bug_O15_absolute_form_target_is_accepted` | `bug_O15_absolute_form_is_accepted` |
| O20 | — | `bug_O20_script_source_is_not_disclosed` |
| D2 | — | `bug_D2_default_error_page_has_space_after_code` |

Test yazılmayan bulgular ve nedenleri: **Y5** (`fork()` başarısızlığı — güvenilir şekilde
tetiklemek için proses limitini doldurmak gerekir), **Y6/O10/O18/O19** (sinyal, log
rotasyonu ve worker'lar arası durum — çok prosesli senaryo kurulumu gerektirir), **O8/O16**
(zamanlama yarışına dayalı), **D-serisi hijyen maddeleri** (statik inceleme).

### Notlar

- `bug_K4_*` testleri varsayılan olarak 20 sn bekler; `WEBSERV_TEST_IDLE_TIMEOUT`
  ortam değişkeni ile değiştirilebilir. Kabul edilebilir bir zaman aşımı değeri
  seçildiğinde (nginx varsayılanı 60 sn) bu değerin de büyütülmesi gerekir — testin
  amacı **hiç** zaman aşımı olmadığını göstermektir.
- `bug_K3_*` Linux'a özgüdür (`/proc`, `RLIMIT_NOFILE`).
- `bug_O4_encoded_traversal_is_rejected_after_decoding` bugün geçiyor; amacı, yüzde
  kodlaması eklenirken `..` kontrolünün decode **sonrasına** taşınmasını garanti etmek.

---

## Doğrulama notları

- Kaynak kodda değişiklik yapılmadı; sunucu yalnızca çalıştırılıp gözlemlendi.
- Yeniden derleme temiz (`make -B`): tek uyarı D3.
- Mevcut config testleri bozulmadı: `test_parser_kit` 28/28, `test_builder_kit` 34/34.
