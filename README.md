# Quizlix

Gra quizowa LAN napisana w C++ i Qt 6.

## Wymagania
- Qt 6.5 lub nowszy (Core, Gui, Widgets, Network)
- CMake 3.19+
- Kompilator C++17 (np. MinGW 64-bit w Qt Creator)

## Uruchomienie w Qt Creator
1. Otwórz `CMakeLists.txt`.
2. Wybierz kit Qt 6 MinGW 64-bit.
3. Zbuduj i uruchom target `Quizlix`.
4. Plik `Data/questions.json` jest kopiowany obok pliku wykonywalnego do folderu `Data`.

## Gra w sieci lokalnej
1. Jeden komputer wybiera „Stwórz pokój” i ustawia liczbę pytań.
2. Pozostali wybierają „Dołącz do pokoju”, wpisują nick i klikają „Dołącz”.
3. Aplikacja wyszukuje hosta przez UDP broadcast w tej samej sieci lokalnej.
4. Host uruchamia grę. Przed każdą rundą uczestnicy głosują na kategorię.
5. Przy remisie wybór kategorii jest losowy. Host prowadzi grę i nalicza punkty.
6. Czas odpowiedzi wynosi 20 sekund. Serwer odrzuca spóźnione i powtórne odpowiedzi.

## Ważne ograniczenia aktualnej bazy
`Data/questions.json` zawiera obecnie 10 przykładowych pytań. Gra nie może zadać więcej unikalnych pytań niż ma w bazie, dlatego przy ustawieniu większej liczby rund zakończy się po wyczerpaniu dostępnych pytań. Aby rozgrywka miała 30 unikalnych rund, należy rozbudować JSON do co najmniej 30 pytań z odpowiednią liczbą pytań w każdej kategorii.

## Sieć
Wykrywanie pokoju używa UDP broadcast na porcie 45454, a połączenie gry TCP na porcie 12345. Zapora systemu Windows musi zezwalać aplikacji na komunikację w sieci prywatnej. Niektóre routery Wi-Fi mają włączoną izolację klientów, która blokuje komunikację między urządzeniami.

## Budowanie wersji Release
W Qt Creator wybierz konfigurację Release i zbuduj target `Quizlix`. Do przenoszenia aplikacji na komputer bez Qt należy użyć mechanizmu wdrażania Qt (np. `windeployqt`) oraz dołączyć folder `Data` z `questions.json`.

## Dołączanie telefonem (lokalnie, bez Internetu)

Warstwa NETWORK obsługuje również HTTP z przeglądarki telefonu na tym samym porcie TCP `12345` i przez ten sam obiekt `QTcpServer`. Nie jest uruchamiany drugi serwer ani dodatkowy port. Serwer rozpoznaje połączenie HTTP lub dotychczasowy strumień TCP/JSON na podstawie pierwszych bajtów.

Adres i kod QR są udostępniane przez API:

```cpp
QString url = server.phoneJoinUrl();
QByteArray qrPng = server.phoneQrPng();
```

Kacper może wyświetlić `qrPng` w lobby. NETWORK nie zmienia samodzielnie plików interface. Strona mobilna i jej zasoby są dołączone do aplikacji przez `network/phoneweb.qrc`.

Aplikacja Qt nadal automatycznie wyszukuje pokój przez UDP Broadcast na porcie `45454`; nie dodano ręcznego wpisywania adresu IP ani portu.

Szczegóły endpointów, sygnałów i kontraktu z gameplay/interface znajdują się w [`docs/NETWORK_CONTRACT.md`](docs/NETWORK_CONTRACT.md).
