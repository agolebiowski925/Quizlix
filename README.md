# Quizlix

Quizlix to gra quizowa dla kilku osób, napisana w C++ z wykorzystaniem Qt 6. Gracze mogą połączyć się ze sobą przez sieć lokalną i wspólnie rozgrywać quiz.

## Wymagania

- Qt 6.5 lub nowszy
- CMake 3.19 lub nowszy
- Kompilator C++17 (np. MinGW 64-bit)

## Jak uruchomić?

1. Otwórz projekt w Qt Creator przez plik `CMakeLists.txt`.
2. Wybierz kit Qt 6 MinGW 64-bit.
3. Zbuduj projekt i uruchom `Quizlix`.
4. Pytania znajdują się w pliku `Data/questions.json`. Podczas budowania są kopiowane obok aplikacji.

## Jak działa gra?

1. Jeden gracz tworzy pokój i wybiera liczbę pytań.
2. Pozostali dołączają do pokoju, wpisując swoje nicki.
3. Aplikacja automatycznie szuka pokoju w tej samej sieci Wi-Fi.
4. Przed każdym pytaniem gracze głosują na jedną z maksymalnie czterech kategorii.
5. Każdy gracz może raz w trakcie gry użyć kontry, żeby wymusić kategorię, na którą zagłosował.
6. Następnie gracze wybierają zagrywkę i przeciwnika, na którego chcą ją wykorzystać.
7. Na odpowiedź na pytanie jest 20 sekund.
8. Za poprawne odpowiedzi przyznawane są punkty. Dodatkowe punkty można zdobyć za szybkość.
9. Po każdej rundzie wyświetlany jest ranking, a na końcu ranking końcowy.

## Baza pytań

Plik `Data/questions.json` zawiera 100 pytań z pięciu kategorii. Liczba rund nie może być większa niż liczba dostępnych pytań. Kategorie, w których skończyły się pytania, nie pojawiają się w kolejnych głosowaniach.

## Połączenie przez sieć

Gra korzysta z dwóch portów:

- `45454` – wyszukiwanie pokoi przez UDP Broadcast.
- `12345` – połączenie z grą przez TCP.

Zapora Windows musi zezwalać aplikacji na połączenia w sieci prywatnej. Urządzenia muszą być w tej samej sieci. Niektóre routery mogą blokować komunikację między nimi.

## Dołączanie przez telefon

Do gry można dołączyć również przez przeglądarkę w telefonie. Telefon musi być podłączony do tej samej sieci Wi-Fi co komputer hosta.

W lobby wyświetlany jest adres strony oraz kod QR, który można zeskanować telefonem.

Strona mobilna jest częścią aplikacji i znajduje się w pliku `network/phoneweb.qrc`. Do połączenia telefonu wykorzystywany jest ten sam port TCP `12345`, więc nie trzeba uruchamiać dodatkowego serwera.

## Budowanie wersji Release

W Qt Creator wybierz konfigurację Release i zbuduj projekt.

Żeby uruchomić grę na komputerze bez zainstalowanego Qt, trzeba skopiować potrzebne biblioteki za pomocą `windeployqt`. Należy też dołączyć folder `Data` z plikiem `questions.json`.

## Dodatkowe informacje

Więcej informacji o komunikacji między modułami znajduje się w pliku `docs/NETWORK_CONTRACT.md`.
