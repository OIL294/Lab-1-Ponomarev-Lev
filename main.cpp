#include <iostream>
#include <iomanip>
#include <sstream>
#include <random>
#include <string>
#include <algorithm>
#include <limits>
#include <optional>
#include <cmath>
#include <fstream>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

static mt19937 rng(random_device{}());

int randInt(int lo, int hi) {
    uniform_int_distribution<int> d(lo, hi);
    return d(rng);
}

optional<long> readLong(const string& prompt) {
    long v;
    cout << prompt;
    if (cin >> v) return v;

    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return nullopt;
}

string doubleToStr(double d) {
    ostringstream oss;
    oss << fixed << setprecision(2) << d;
    return oss.str();
}

int visualLength(const string& str) {
    int len = 0;
    for (size_t i = 0; i < str.length(); ++i) {
        if ((str[i] & 0xC0) != 0x80) {
            len++;
        }
    }
    return len;
}

struct GameState {
    int year = 1;
    long population = 100;
    long grain = 2800;
    long acres = 1000;
    long landPrice = 0;

    long starved = 0;
    long arrivals = 0;
    bool plague = false;
    long harvestTotal = 0;
    long harvestPerAcre = 0;
    long rats = 0;

    double totalStarvPct = 0.0;
    int roundsPlayed = 0;
};

struct RoundInput {
    long buy = 0, sell = 0, food = 0, seed = 0;
};


void saveGame(const GameState& s, int slot) {
    string filename = "save" + to_string(slot) + ".txt";
    ofstream fout(filename);
    if (fout.is_open()) {
        fout << s.year << "\n"
            << s.population << "\n"
            << s.grain << "\n"
            << s.acres << "\n"
            << s.starved << "\n"
            << s.arrivals << "\n"
            << s.plague << "\n"
            << s.harvestTotal << "\n"
            << s.harvestPerAcre << "\n"
            << s.rats << "\n"
            << s.totalStarvPct << "\n"
            << s.roundsPlayed << "\n";
    }
}


bool loadGame(GameState& s, int slot) {
    string filename = "save" + to_string(slot) + ".txt";
    ifstream fin(filename);
    if (fin.is_open()) {
        fin >> s.year >> s.population >> s.grain >> s.acres
            >> s.starved >> s.arrivals >> s.plague
            >> s.harvestTotal >> s.harvestPerAcre >> s.rats
            >> s.totalStarvPct >> s.roundsPlayed;
        return true;
    }
    return false;
}

void printLine() {
    cout << "+" << string(40, '-') << "+" << string(33, '-') << "+\n";
}

void printRow(const string& key, const string& value) {
    int keyLen = visualLength(key);
    int valLen = visualLength(value);

    int keyPad = (38 > keyLen) ? (38 - keyLen) : 0;
    int valPad = (31 > valLen) ? (31 - valLen) : 0;

    cout << "| " << key << string(keyPad, ' ') << " | " << value << string(valPad, ' ') << " |\n";
}

void printSummary(const GameState& s, const RoundInput& in, long grainLeft, long acresLeft, long foodNeeded) {
    cout << "\n======================================================================\n";
    cout << "                       СВОДКА ВАШИХ РАСПОРЯЖЕНИЙ\n";
    cout << "======================================================================\n";
    printLine();
    if (in.buy > 0) printRow("Куплено земли", to_string(in.buy) + " акров");
    if (in.sell > 0) printRow("Продано земли", to_string(in.sell) + " акров");
    printRow("Итоговое количество земли", to_string(acresLeft) + " акров");
    printRow("Засеяно будет", to_string(in.seed) + " акров");
    printRow("Пшеницы выделено на еду", to_string(in.food) + " буш.");
    printRow("Требуется еды для людей", to_string(foodNeeded) + " буш.");

    long fedPeople = std::min(in.food / 20, s.population);
    long expectedStarved = s.population - fedPeople;

    if (expectedStarved > 0) {
        printRow("Внимание! Ожидается голод", "-" + to_string(expectedStarved) + " чел.");
    }
    else {
        printRow("Еды хватает", "Всем");
    }
    printRow("Остаток пшеницы в амбарах", to_string(grainLeft) + " буш.");
    printLine();
}

bool playRound(GameState& s) {
    s.landPrice = randInt(17, 26);

    cout << "\n======================================================================\n";
    cout << "                       ОТЧЕТ ЗА " << s.year << " ГОД ПРАВЛЕНИЯ\n";
    cout << "======================================================================\n";
    printLine();

    if (s.year > 1) {
        printRow("--- ИЗМЕНЕНИЯ ЗА ПРОШЛЫЙ ГОД ---", "");
        long prevPop = s.population * (s.plague ? 2 : 1) + s.starved - s.arrivals;
        long prevGrain = s.grain - s.harvestTotal + s.rats;

        printRow("Люди: было / пришло / стало",
            to_string(prevPop) + " / +" + to_string(s.arrivals) + " / " + to_string(s.population) + " чел.");
        if (s.starved > 0) printRow("  (из них умерло от голода)", "-" + to_string(s.starved) + " чел.");
        if (s.plague) printRow("  (чума уничтожила половину)", "Была");

        printRow("Пшеница: было / урожай / крысы",
            to_string(prevGrain) + " / +" + to_string(s.harvestTotal) + " / -" + to_string(s.rats) + " буш.");
        printRow("Пшеница: итоговый остаток", to_string(s.grain) + " буш.");
        printLine();
    }

    long foodNeeded = s.population * 20;
    long maxCultivable = s.population * 10;
    long maxSow = std::min(s.acres, maxCultivable);
    long seedCost = maxSow / 2;

    long balanceAfterFood = s.grain - foodNeeded;
    long balanceAfterSeed = balanceAfterFood - seedCost;

    printRow("--- БАЛАНС ПШЕНИЦЫ ---", "");
    printRow("1. В амбарах на начало года", to_string(s.grain) + " буш.");
    printRow("2. На еду (" + to_string(s.population) + " чел. x 20)", "-" + to_string(foodNeeded) + " буш.");
    printRow("3. На семена (макс. " + to_string(maxSow) + " акров x 0.5)", "-" + to_string(seedCost) + " буш.");

    if (balanceAfterSeed < 0) {
        long shortage = std::abs(balanceAfterSeed);
        long acresToSellCalc = (shortage + s.landPrice - 1) / s.landPrice;
        printRow(">>> ИТОГ: НЕХВАТКА ПШЕНИЦЫ!", "Не хватает " + to_string(shortage) + " буш.");
        printRow("", "");
        printRow("Цена земли в этом году", to_string(s.landPrice) + " буш./акр");
        printRow(">>> Для еды и семян нужно продать", to_string(acresToSellCalc) + " акров земли");
    }
    else {
        long acresToBuy = balanceAfterSeed / s.landPrice;
        printRow(">>> ИТОГ: Свободный остаток", to_string(balanceAfterSeed) + " буш.");
        printRow("", "");
        printRow("Цена земли в этом году", to_string(s.landPrice) + " буш./акр");
        printRow(">>> На свободную пшеницу можно купить", to_string(acresToBuy) + " акров земли");
    }

    printLine();

    printRow("--- БАЛАНС ЗЕМЛИ ---", "");
    printRow("1. Всего акров в наличии", to_string(s.acres) + " акров");
    printRow("2. Могут обработать (" + to_string(s.population) + " чел. x 10)", to_string(maxCultivable) + " акров");
    printRow("3. Урожай (макс. посев " + to_string(maxSow) + " акр.)",
        to_string(maxSow * 1) + "/" + to_string((maxSow * 7) / 2) + "/" + to_string(maxSow * 6) + " (м/с/м)");
    printLine();

    RoundInput in;
    long grainLeft, acresLeft;

    while (true) {
        grainLeft = s.grain;
        acresLeft = s.acres;
        in = { 0, 0, 0, 0 };
        bool badInput = false;

        cout << "\nЧто пожелаешь, повелитель?\n";

        // 1. ПОКУПКА ЗЕМЛИ
        while (true) {
            long freeGrain = s.grain - foodNeeded - seedCost;
            if (freeGrain < 0) freeGrain = 0;
            long maxBuy = freeGrain / s.landPrice;

            string p = "Сколько акров повелеваешь купить? (Всего земли: " + to_string(acresLeft) + ", Макс. реком. покупка: " + to_string(maxBuy) + "): ";
            auto opt = readLong(p);
            if (!opt) { badInput = true; break; }

            in.buy = *opt;
            if (in.buy < 0) {
                cout << "  [!] Ошибка: значение не может быть отрицательным.\n"; continue;
            }
            if (in.buy * s.landPrice > grainLeft) {
                cout << "  [!] Ошибка: недостаточно пшеницы. У вас есть " << grainLeft << " буш.\n"; continue;
            }
            grainLeft -= in.buy * s.landPrice;
            acresLeft += in.buy;
            break;
        }
        if (badInput) { cout << "\n[!] Неверный ввод. Начинаем распоряжения заново.\n"; continue; }

        // 2. ПРОДАЖА ЗЕМЛИ
        while (true) {
            long currentFoodNeeded = s.population * 20;
            long currentMaxSow = std::min(acresLeft, maxCultivable);
            long currentSeedCost = currentMaxSow / 2;
            long currentDeficit = (currentFoodNeeded + currentSeedCost) - grainLeft;
            long needToSell = (currentDeficit > 0) ? (currentDeficit + s.landPrice - 1) / s.landPrice : 0;

            string p = "Сколько акров повелеваешь продать? (Всего земли: " + to_string(acresLeft) + ", Мин. реком. продажа: " + to_string(needToSell) + "): ";
            auto opt = readLong(p);
            if (!opt) { badInput = true; break; }

            in.sell = *opt;
            if (in.sell < 0) {
                cout << "  [!] Ошибка: значение не может быть отрицательным.\n"; continue;
            }
            if (in.sell > acresLeft) {
                cout << "  [!] Ошибка: у вас только " << acresLeft << " акров земли.\n"; continue;
            }
            grainLeft += in.sell * s.landPrice;
            acresLeft -= in.sell;
            break;
        }
        if (badInput) { cout << "\n[!] Неверный ввод. Начинаем распоряжения заново.\n"; continue; }

        // 3. ЕДА
        while (true) {
            string p = "Сколько бушелей повелеваешь съесть? (Требуется еды людям: " + to_string(foodNeeded) + "): ";
            auto opt = readLong(p);
            if (!opt) { badInput = true; break; }

            in.food = *opt;
            if (in.food < 0) {
                cout << "  [!] Ошибка: значение не может быть отрицательным.\n"; continue;
            }
            if (in.food > grainLeft) {
                cout << "  [!] Ошибка: у вас есть только " << grainLeft << " буш.\n"; continue;
            }
            grainLeft -= in.food;
            break;
        }
        if (badInput) { cout << "\n[!] Неверный ввод. Начинаем распоряжения заново.\n"; continue; }

        // 4. ПОСЕВ
        while (true) {
            string p = "Сколько акров повелеваешь засеять? (Максимум можно обработать: " + to_string(min(min(acresLeft, maxCultivable), grainLeft * 2)) + "): ";
            auto opt = readLong(p);
            if (!opt) { badInput = true; break; }

            in.seed = *opt;
            if (in.seed < 0) {
                cout << "  [!] Ошибка: значение не может быть отрицательным.\n"; continue;
            }
            if (in.seed > acresLeft) {
                cout << "  [!] Ошибка: у вас только " << acresLeft << " акров земли.\n"; continue;
            }
            if (in.seed > maxCultivable) {
                cout << "  [!] Ошибка: у вас недостаточно людей. Максимум: " << maxCultivable << " акров.\n"; continue;
            }
            long currentSeedCost = static_cast<long>(in.seed * 0.5);

            if (currentSeedCost > grainLeft) {
                long maxAcresBySeed = grainLeft * 2;
                cout << "  [!] Ошибка: у вас хватает семян только на " << maxAcresBySeed << " акров.\n";
                continue;
            }

            grainLeft -= currentSeedCost;
            break;
        }
        if (badInput) { cout << "\n[!] Неверный ввод. Начинаем распоряжения заново.\n"; continue; }

        printSummary(s, in, grainLeft, acresLeft, foodNeeded);

        auto confirmOpt = readLong("\nПодтверждаете свои распоряжения? (1 - Да, 0 - Ввести заново): ");
        if (!confirmOpt) {
            cout << "\n[!] Неверный ввод. Начинаем распоряжения заново.\n";
            continue;
        }

        if (*confirmOpt == 1) {
            break;
        }
        cout << "\nХорошо, повелитель. Введите распоряжения заново.\n";
    }

    s.acres = acresLeft;
    s.grain = grainLeft;

    long yield = (in.seed > 0) ? randInt(1, 6) : 0;
    s.harvestTotal = in.seed * yield;
    s.harvestPerAcre = yield;
    s.grain += s.harvestTotal;

    long maxRats = static_cast<long>(s.grain * 0.07);
    s.rats = (maxRats > 0) ? randInt(0, static_cast<int>(maxRats)) : 0;
    s.grain -= s.rats;

    long fed = std::min(in.food / 20, s.population);
    s.starved = s.population - fed;

    double starvPct = (s.population > 0) ? 100.0 * s.starved / s.population : 0.0;
    s.totalStarvPct += starvPct;
    s.roundsPlayed++;

    if (s.starved > 0.45 * s.population) {
        cout << "\n" << s.starved << " человек умерли от голода — это больше 45% "
            "населения!\nВаше правление окончено, народ не простит вам этого.\n";
        return false;
    }

    long arrivals = s.starved / 2 + (5 - yield) * s.grain / 600 + 1;
    if (arrivals < 0)  arrivals = 0;
    if (arrivals > 50) arrivals = 50;
    s.arrivals = arrivals;

    s.plague = (randInt(1, 100) <= 15);

    s.population = s.population - s.starved + s.arrivals;
    if (s.plague) s.population /= 2;
    if (s.population < 0) s.population = 0;

    if (s.population == 0) {
        cout << "\nВсе население города вымерло. Игра окончена.\n";
        return false;
    }

    s.year++;
    return true;
}

void finalScore(const GameState& s) {
    double P = (s.roundsPlayed > 0) ? s.totalStarvPct / s.roundsPlayed : 0.0;
    double L = (s.population > 0) ? double(s.acres) / s.population : 0.0;

    cout << "\n======================================================================\n";
    cout << "                         ИТОГИ ПРАВЛЕНИЯ\n";
    cout << "======================================================================\n";
    printLine();
    printRow("Среднегодовой процент голода", doubleToStr(P) + "%");
    printRow("Акров земли на 1 жителя", doubleToStr(L));
    printRow("Остаток населения", to_string(s.population) + " чел.");
    printRow("Остаток земли", to_string(s.acres) + " акров");
    printRow("Остаток пшеницы", to_string(s.grain) + " буш.");
    printLine();
    cout << "\n";

    if (P > 33 && L < 7) {
        cout << "Из-за вашей некомпетентности в управлении, народ устроил бунт "
            "и изгнал вас из города. Теперь вы вынуждены влачить жалкое "
            "существование в изгнании.\n";
    }
    else if (P > 10 && L < 9) {
        cout << "Вы правили железной рукой, подобно Нерону и Ивану Грозному. "
            "Народ вздохнул с облегчением, и никто больше не желает "
            "видеть вас правителем.\n";
    }
    else if (P > 3 && L < 10) {
        cout << "Вы справились вполне неплохо, у вас, конечно, есть "
            "недоброжелатели, но многие хотели бы увидеть вас во главе "
            "города снова.\n";
    }
    else {
        cout << "Фантастика! Карл Великий, Дизраэли и Джефферсон вместе не "
            "справились бы лучше.\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    cout << "======================================================================\n";
    cout << "                 ДОБРО ПОЖАЛОВАТЬ В 'ПРАВИТЕЛЬ ЕГИПТА'!\n";
    cout << "======================================================================\n";
    cout << "Вы — великий фараон Древнего Египта. Ваша цель — успешно\n";
    cout << "править государством на протяжении 10 лет, обеспечив\n";
    cout << "процветание своему народу.\n\n";
    cout << "Главный критерий вашего успеха (оценка в конце игры) — это\n";
    cout << "среднегодовой процент умерших от голода и количество акров\n";
    cout << "земли на одного жителя. Чтобы получить наивысшую оценку,\n";
    cout << "вам нужно удерживать голод на уровне не более 3% и иметь\n";
    cout << "не менее 10 акров земли на каждого жителя.\n\n";
    cout << "Вам предстоит распределять пшеницу на еду и семена, а также\n";
    cout << "покупать и продавать землю. Помните: каждый житель съедает\n";
    cout << "20 бушелей пшеницы в год и может обработать максимум\n";
    cout << "10 акров земли. Остерегайтесь голода, крыс и чумы!\n";
    cout << "======================================================================\n\n";

    GameState s;
    int currentSlot = 0;
    bool loaded = false;

    bool hasSaves = false;
    for (int i = 1; i <= 5; ++i) {
        ifstream f("save" + to_string(i) + ".txt");
        if (f.good()) {
            hasSaves = true;
            break;
        }
    }

    if (hasSaves) {
        cout << "Найдены сохранения:\n";
        for (int i = 1; i <= 5; ++i) {
            GameState temp;
            if (loadGame(temp, i)) {
                cout << "  [" << i << "] Год: " << temp.year
                    << " | Население: " << temp.population
                    << " чел. | Земля: " << temp.acres
                    << " акр. | Пшеница: " << temp.grain << " буш.\n";
            }
        }
        cout << "  [0] Начать новую игру\n";

        while (true) {
            auto choiceOpt = readLong("Выберите вариант (0-5): ");
            if (!choiceOpt) continue;
            long choice = *choiceOpt;

            if (choice == 0) {
                break;
            }
            else if (choice >= 1 && choice <= 5) {
                if (loadGame(s, choice)) {
                    currentSlot = choice;
                    loaded = true;
                    cout << "Игра успешно загружена из слота " << currentSlot << ".\n";
                    break;
                }
                else {
                    cout << "[!] Ошибка: не удалось загрузить сохранение.\n";
                }
            }
            else {
                cout << "[!] Неверный ввод. Введите число от 0 до 5.\n";
            }
        }
    }
    else {
        cout << "Сохранений не найдено. Предлагаем начать новую игру.\n";
    }

    if (!loaded) {
        for (int i = 1; i <= 5; ++i) {
            ifstream f("save" + to_string(i) + ".txt");
            if (!f.good()) {
                currentSlot = i;
                break;
            }
        }

        if (currentSlot == 0) {
            cout << "Все слоты сохранений заняты. Выберите слот для перезаписи (1-5): ";
            while (true) {
                auto choiceOpt = readLong("");
                if (choiceOpt && *choiceOpt >= 1 && *choiceOpt <= 5) {
                    currentSlot = *choiceOpt;
                    break;
                }
                cout << "Неверный ввод. Введите от 1 до 5: ";
            }
        }
        cout << "Игра будет автоматически сохраняться в слот " << currentSlot << ".\n";
    }

    while (true) {
        auto startOpt = readLong("\nГотовы приступить к правлению? (1 - Да, 0 - Выйти из игры): ");
        if (!startOpt) {
            cout << "  [!] Ошибка: введите целое число.\n";
            continue;
        }
        if (*startOpt == 0) {
            cout << "Вы решили не начинать правление. До свидания!\n";
            return 0;
        }
        else if (*startOpt == 1) {
            break;
        }
        else {
            cout << "  [!] Ошибка: введите 1 (Да) или 0 (Нет).\n";
        }
    }

    bool survived = true;

    while (s.year <= 10) {

        if (!playRound(s)) {
            survived = false;
            break;
        }

        saveGame(s, currentSlot);
    }

    if (survived && s.year > 10) {
        finalScore(s);
    }

    return 0;
}