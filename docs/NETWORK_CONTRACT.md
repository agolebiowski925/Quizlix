# Quizlix – kontrakt modułu NETWORK

## Zakres zmian Adama

Projekt łączy warstwę NETWORK, logikę gameplay i interfejs desktopowy oraz mobilny. `MainWindow` pełni rolę hostowego koordynatora faz gry, a `GameManager` pozostaje autorytatywnym źródłem reguł i punktacji.

## Automatyczne dołączanie

### Aplikacja Qt

Dotychczasowy mechanizm pozostaje bez zmian:

1. `ServerDiscovery::startSearching()` nasłuchuje UDP Broadcast na porcie `45454`.
2. Host rozgłasza nazwę pokoju i port TCP `12345`.
3. Klient odbiera adres nadawcy datagramu i port z ogłoszenia.
4. `MainWindow::onServerFound()` automatycznie wywołuje `Client::connectToServer()`.

Nie dodano ekranu ręcznego wpisywania IP ani portu. Użytkownik aplikacji Qt nadal podaje tylko nick.

### Telefon

Telefon nie wymaga osobnego portu ani drugiego `QTcpServer`.

#### Wybór transportu

`Qt Network` dostarcza w projekcie `QTcpServer` i sockety TCP, ale nie jest gotowym serwerem HTTP ani WebSocket. W CMake nie dodano `Qt6::HttpServer` ani `Qt6::WebSockets`, ponieważ są to osobne moduły i nie zakładamy ich obecności w zestawie Qt 6.12. Zamiast dokładania zależności HTTP/WebSocket, niewielki parser HTTP obsługuje `GET` i `POST` bezpośrednio na istniejącym `QTcpServer`.

Komunikacja przeglądarki wykorzystuje krótkie żądania HTTP i polling co około 500 ms. Jest to prostsze od WebSocketów dla aktualnych mechanik Quizlix i działa w zwykłej przeglądarce bez Internetu. Zasoby strony są wbudowane w aplikację jako Qt Resource (`phoneweb.qrc`). Generator QR jest lokalnym kodem C++ i nie korzysta z zewnętrznej biblioteki ani usługi.

- Ten sam obiekt `QTcpServer` nasłuchuje na porcie pokoju (w obecnym projekcie `12345`).
- Po pierwszych bajtach połączenie jest rozpoznawane jako dotychczasowe ramki TCP/JSON albo żądanie HTTP przeglądarki.
- `GET /` zwraca stronę mobilną z zasobów Qt.
- `POST /api/join` rejestruje gracza telefonu i zwraca token sesji.
- `GET /api/events?after=N` pobiera zdarzenia hosta od wskazanego numeru sekwencji.
- `POST /api/command` przekazuje polecenie telefonu do tego samego sygnału `Server::messageReceived`, którego używają klienci Qt.
- `POST /api/command` z `type=leave` usuwa gracza telefonu z pokoju.

Hostowy adres dla telefonu jest wyznaczany automatycznie przez `Server::phoneJoinUrl()`. Kod QR jest dostępny jako PNG przez `Server::phoneQrPng()` lub jako SVG przez `Server::phoneQrSvg()`. Generator QR działa lokalnie i nie wymaga biblioteki ani usługi zewnętrznej.

## Publiczne API warstwy telefonu

Po uruchomieniu `server.startServer(12345)` można pobrać:

```cpp
const QString url = server.phoneJoinUrl();
const QByteArray qrPng = server.phoneQrPng();
```

Przykład przekazania grafiki do istniejącego `QLabel` w lobby:

```cpp
QPixmap qr;
qr.loadFromData(server.phoneQrPng(), "PNG");
qrLabel->setPixmap(qr);
```

Widok lobby wyświetla adres oraz obraz QR zwrócony przez NETWORK.

## Kontrakt dla Maksa (gameplay)

Host jest jedynym autorytatywnym źródłem stanu. Serwer przyjmuje polecenia klienta, sprawdza ich strukturę i przekazuje je do `messageReceived(playerId, QByteArray)`. Nie przyznaje punktów i nie ocenia poprawności odpowiedzi — robi to `GameManager` po stronie hosta.

Polecenia klienta obsługiwane przez walidator:

| `type` | Wymagane pola |
|---|---|
| `join` | `playerName` – wyłącznie przed rejestracją |
| `category_vote` | `category` |
| `counter_used` | `counterId` opcjonalne – szczegóły należą do gameplay |
| `tactic_selected` | `tacticId`, `targetPlayerId` |
| `answer` | `questionId`, `answerId` |
| `leave` | brak dodatkowych pól |

Serwer przekazuje `playerId` jako osobny argument sygnału. Klient nie może wybrać ID gracza polem JSON.

Logika `MainWindow` przekazuje polecenia do `GameManager`: `category_vote` uruchamia głosowanie, `counter_used` jest sprawdzane według limitu jednej kontry na grę, `tactic_selected` waliduje zagrywkę i cel, a `answer` jest oceniane z czasem zmierzonym po stronie hosta. Komunikaty faz są wysyłane zarówno do klientów Qt, jak i do sesji telefonicznych.

## Wspólny format JSON

Dotychczasowy format płaski został zachowany, aby nie zepsuć obecnej integracji:

```json
{
  "v": 1,
  "messageId": "uuid",
  "type": "category_vote",
  "category": "science"
}
```

`NetworkMessage::serialize()` automatycznie dodaje `v` i unikalny `messageId`, a następnie kończy ramkę znakiem nowej linii. Obie wartości są wymagane przez walidator komunikatów. TCP jest strumieniem, dlatego odbiór rozdziela ramki według `\n` i przechowuje niepełną końcówkę w buforze przypisanym do konkretnego socketu. Serwer waliduje również komunikaty wychodzące, zanim roześle je do klientów.

Pola kontekstowe `roomId`, `roundId`, `questionId` i `playerId` powinny być uzupełniane przez hosta, gdy zostaną ustalone przez logikę gry. Nie są wymuszane w obecnym etapie, ponieważ istniejące `MainWindow` i gameplay jeszcze ich nie przekazują we wszystkich fazach.

## Komunikaty hosta

Klient desktopowy korzysta z komunikatów:

- `welcome`
- `players`
- `category_vote_request`
- `question`
- `timer`
- `question_end`
- `ranking`
- `game_over`
- `room_closed`

Warstwa mobilna rozpoznaje powyższe oraz dodatkowe komunikaty:

- `game_started`
- `category_vote_started`
- `category_vote_result`
- `tactics_available`
- `question_started`
- `answer_result`
- `round_result`
- `game_finished`
- `error`

Host wysyła komunikaty faz przez `Server::sendToAll()` lub `Server::sendToPlayer()`. Wiadomości trafiają do klientów Qt i telefonów.

## Sygnały NETWORK

| Sygnał | Znaczenie |
|---|---|
| `playerConnected(Player)` | Zarejestrowano klienta Qt lub telefon |
| `playerDisconnected(int)` | Gracz opuścił pokój, rozłączył się lub wygasła sesja telefonu |
| `messageReceived(int, QByteArray)` | Zweryfikowane polecenie gracza |
| `connectionError(QString)` | Błąd serwera lub socketu |
| `Client::connected()` | Klient Qt połączony |
| `Client::disconnected()` | Klient Qt rozłączony |
| `Client::messageReceived(QByteArray)` | Ramka JSON od hosta |
| `Client::connectionError(QString)` | Błąd klienta |

## Walidacja i limity

- Maksymalny rozmiar ramki TCP: 64 KB.
- Maksymalny rozmiar nagłówków HTTP: 16 KB.
- Maksymalna treść żądania HTTP: 64 KB.
- Maksymalny nick: 20 znaków.
- Maksymalnie 64 jednoczesne połączenia transportowe i 64 zarejestrowanych graczy.
- Sesja telefonu jest identyfikowana tokenem UUID.
- Bez aktywności telefonu przez 180 sekund sesja jest zamykana.
- Bufor zdarzeń telefonu przechowuje maksymalnie 256 ostatnich komunikatów.
- Polecenia z nieznanym lub niedozwolonym `type` są odrzucane.
- `playerId` z JSON klienta jest ignorowany/usuwany; identyfikator pochodzi z połączenia lub tokenu.
- Błędna ramka TCP rozłącza tylko wadliwy socket; nie czyści buforów pozostałych graczy.

## Integracja z interface i gameplay

Lobby hosta korzysta z `phoneJoinUrl()` i `phoneQrPng()` i wyświetla je graczom. Ekrany wyboru zagrywki i celu są używane przez klientów desktopowych, a strona mobilna udostępnia odpowiadające im kontrolki. `MainWindow` koordynuje głosowanie, kontrę, wybór zagrywek, pytania, timer i ranking. `GameManager` sprawdza poprawność wyborów i nalicza punkty; efekty zagrywek są przekazywane indywidualnie graczowi będącemu celem.

## Testowanie

Po zbudowaniu:

1. Uruchom hosta i sprawdź, czy UDP discovery nadal wykrywa pokój.
2. Uruchom drugi klient Qt – powinien automatycznie połączyć się bez IP/portu.
3. Na telefonie w tej samej sieci zeskanuj kod QR wyświetlany w lobby hosta.
4. Dołącz przez nick, sprawdź czy telefon pojawia się na liście graczy.
5. Rozpocznij grę i sprawdź głosowanie, kontrę, wybór zagrywki i celu, pytania, timer oraz ranking.
6. Wyślij odpowiedź z telefonu i sprawdź, czy host otrzymał ją jako `messageReceived` z właściwym `playerId`.
7. Opuść pokój na telefonie i sprawdź aktualizację listy graczy.

Testy jednostkowe sieci: `network_module_test`. Testy obecnego serwera i klienta: `server_test`, `client_test`.
