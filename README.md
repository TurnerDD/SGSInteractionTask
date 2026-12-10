# SGS Interaction Task

**Zadanie 2 – Interakcje, pickupy i prosty HUD**

Projekt rekrutacyjny wykonany w Unreal Engine 5 z wykorzystaniem C++ i Blueprintów. Poza realizacją podstawowych wymagań zadania zależało mi na pokazaniu modularności systemów, ich rozszerzalności oraz przepływu danych pomiędzy logiką gameplayową a HUD.

## 1. Uruchomienie projektu

**Wymagania:**
- Unreal Engine 5.8.4
- Visual Studio 2022 z obsługą C++
- Git LFS (w przypadku pobierania projektu z repozytorium)

**Instrukcja:**

1. Pobierz projekt wraz z assetami (`git lfs pull` w przypadku klonowania repozytorium).
2. Wygeneruj pliki projektu Visual Studio z poziomu `SGSInteractionTask.uproject`.
3. Skompiluj projekt w konfiguracji `Development Editor | Win64`.
4. Otwórz `SGSInteractionTask.uproject` i uruchom rozgrywkę przez Play (PIE).

Mapa `Lvl_InteractionShowcase` jest ustawiona jako domyślna mapa edytora i gry.

Projekt nie wymaga instalowania zewnętrznych pluginów.

## 2. Sterowanie

| Klawisz | Akcja |
|---|---|
| WASD | Poruszanie się |
| Mysz | Rozglądanie się |
| Spacja | Skok |
| E | Interakcja |
| G | Upuszczenie wyposażenia |
| PPM | Celowanie |
| LPM | Strzał podczas celowania |
| R | Przeładowanie |
| F3 | Przełączenie wizualizacji debugowania |

HUD wyświetla dostępne akcje w zależności od aktualnego kontekstu rozgrywki. Sterowanie można zmienić w `IMC_Default`, a mapowanie ruchu myszy w `IMC_MouseLook`. Podpowiedzi klawiszy w HUD korzystają z aktualnego mapowania Enhanced Input, zamiast przechowywać na sztywno nazwy klawiszy.

## 3. Scena demonstracyjna

Przygotowałem mapę testową podzieloną na pięć stanowisk:

| Stanowisko | Co można przetestować |
|---|---|
| **01 / Weapon Equipment** | Podnoszenie, zamianę i upuszczanie broni, celowanie oraz strzelanie. |
| **02 / Ammunition** | Zbieranie różnych typów amunicji, zarządzanie zapasem i przeładowanie. |
| **03 / Target Selection** | Bezpośredni wybór celu, wspomaganie selekcji i priorytetyzację obiektów. |
| **04 / Generic Interaction** | Różne zachowania obiektów korzystających z tego samego interfejsu interakcji. |
| **05 / Sandbox** | Swobodne testowanie systemu przy większym zagęszczeniu pickupów. |

Na stanowisku Target Selection znajdują się trzy opisane eksperymenty. Po włączeniu debug visualization (F3) można obserwować trace'y, kandydatów do interakcji oraz wyniki ich oceny.

## 4. Realizacja wymagań zadania

| Wymaganie | Implementacja |
|---|---|
| Interakcja z obiektami świata | `IInteractable` i `UInteractionComponent`. |
| Pickup broni | Podnoszenie i wyposażanie różnych wariantów broni. |
| Pickup amunicji | Zbieranie amunicji do zapasu przypisanego do jej typu. |
| Informacje o broni i amunicji | Aktualna broń, stan magazynka i zapas odpowiedniego typu amunicji. |
| Komunikat interakcji | Kontekstowy prompt oraz informacje o wybranym obiekcie. |
| Highlight (opcjonalne) | `UHighlightComponent` i materiał post-process wykorzystujący Custom Depth/Stencil. |
| Priorytetyzacja celu (opcjonalne) | Ocena kandydatów na podstawie kierunku patrzenia, odległości i priorytetu. |

Zrealizowane zostały zarówno wymagania MVP, jak i oba elementy opcjonalne.

## 5. Architektura i decyzje projektowe

### System interakcji

`IInteractable` definiuje wspólny kontrakt dla obiektów interaktywnych. `UInteractionComponent` odpowiada za wykrywanie, wybór i obsługę celu interakcji, bez znajomości konkretnej klasy obiektu.

Do selekcji celu wykorzystałem Line Trace oraz Multi Sphere Sweep. Prawidłowe bezpośrednie trafienie ma pierwszeństwo. Jeżeli nie uda się w ten sposób wybrać celu, kandydaci wykryci przez sweep oceniani są na podstawie:

- Dopasowania do kierunku patrzenia.
- Odległości.
- Indywidualnego priorytetu interakcji.

Przy wyborze uwzględniana jest również dostępność i widoczność obiektu. Dzięki temu interakcja z mniejszymi przedmiotami nie wymaga idealnego trafienia w nie celownikiem.

### Wyposażenie i amunicja

Poszczególne odpowiedzialności rozdzieliłem pomiędzy komponenty:

- `UEquipmentComponent` – zarządzanie wyposażeniem, podnoszenie, zamiana i upuszczanie przedmiotów.
- `UAmmoComponent` – przechowywanie i modyfikowanie zapasów amunicji.
- `UHighlightComponent` – obsługa wizualnego wyróżnienia obiektów.

`UEquipmentComponent` korzysta z interfejsu `IEquippable`, dzięki czemu nie jest ograniczony wyłącznie do obsługi broni.

Parametry broni i amunicji znajdują się w Data Assets, a typy amunicji identyfikowane są za pomocą Gameplay Tags. Broń posiada własny stan magazynka, niezależny od zapasu amunicji gracza.

### HUD i przepływ danych

Zależało mi na tym, aby HUD nie musiał co klatkę odpytywać komponentów o aktualny stan rozgrywki.

Aktualizacja danych odbywa się za pomocą delegatów informujących o zmianach wyposażenia, amunicji, stanu broni oraz kontekstu interakcji. Widgety reagują na te zmiany, zamiast samodzielnie zarządzać logiką gameplayową.

Tick w HUD wykorzystywany jest do aktualizacji pozycji widgetu informacji o celu, który wyświetlany jest względem pozycji obiektu w świecie.

### Rozszerzalność i skalowalność

System oparłem na kompozycji komponentów, interfejsach, Data Assets i konfigurowalnych Blueprintach. Chciałem, aby poszczególne rozwiązania można było stosunkowo łatwo przenosić do innych projektów, a tworzenie większej liczby assetów nie wymagało powielania kodu.

Przykładem są dostępne w projekcie warianty broni i amunicji – pięć modeli broni oraz cztery typy amunicji korzystają ze wspólnych klas aktorów. Przygotowanie kolejnego wariantu sprowadza się przede wszystkim do konfiguracji Data Assetu, Blueprintu i przypisania odpowiednich assetów.

Dodałem również dwa przykładowe Blueprinty demonstrujące rozszerzalność samego systemu interakcji:

- `BP_InteractableCube` – prosta interakcja z konfigurowalnym priorytetem i dostępnością.
- `BP_InteractableToggleCube` – zmiana stanu obiektu, jego materiału oraz informacji wyświetlanych w HUD.

Oba korzystają z istniejącego interfejsu i komponentu highlightu. Ich implementacja nie wymagała zmian w kodzie C++ ani logice HUD.

Takie podejście pozwala oddzielić pracę programistyczną od produkcji contentu i umożliwia designerom samodzielne przygotowywanie kolejnych obiektów w ramach istniejących systemów.

## 6. Podział C++ / Blueprint

| C++ | Blueprint |
|---|---|
| Interfejsy i komponenty gameplayowe | Konfiguracja aktorów i komponentów |
| Detekcja i priorytetyzacja interakcji | Prezentacja wizualna obiektów |
| Zarządzanie wyposażeniem i amunicją | Widgety HUD |
| Logika broni | Przykładowe obiekty interaktywne |
| Definicje danych i delegaty | Integracja materiałów, dźwięku i assetów |

W C++ zaimplementowałem przede wszystkim logikę, która powinna być reużywalna i niezależna od konkretnych assetów. Blueprinty wykorzystałem do konfiguracji systemów, prezentacji oraz implementacji zachowań specyficznych dla poszczególnych obiektów.

## 7. Założenia i ograniczenia

Celowo rozszerzyłem podstawowy zakres zadania o zamianę i fizyczne upuszczanie wyposażenia, różne typy amunicji, podstawowe strzelanie, przeładowanie oraz kontekstowe podpowiedzi sterowania.

Nie chodziło o stworzenie kompletnego systemu walki, ale o pokazanie współpracy komponentów i przepływu informacji do HUD w sytuacji, w której stan kilku systemów zmienia się podczas rozgrywki.

Przyjęte założenia:

- Rozgrywka jednoosobowa.
- Jeden aktywnie wyposażony przedmiot, bez pełnego systemu ekwipunku.
- Uproszczone strzelanie i przeładowanie, bez obrażeń, balistyki i zaawansowanych animacji broni.
- Debug visualization dostępne w konfiguracjach deweloperskich.
- Scena demonstracyjna w formie blockoutu, skupiona na prezentacji funkcjonalności.

## 8. Wykorzystane assety

- Unreal Engine First Person Template – Epic Games.
- FPS Weapon Bundle – Deadghost Interactive.

Zewnętrzne assety zostały wykorzystane do przygotowania warstwy wizualnej i demonstracji systemów gameplayowych. Podlegają warunkom swoich oryginalnych licencji (Unreal Marketplace).