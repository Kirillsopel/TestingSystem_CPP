#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <cstdint>
#include <cassert>
#include <ctime>

using namespace std;

const string TESTS_FILE = "tests_db.txt";
const string RESULTS_FILE = "results_log.txt";
const string TUTOR_PASSWORD = "1234";

struct AnswerOption {
    int id;
    string text;
    bool isCorrect;
};

typedef vector<int> IntList;
typedef vector<string> StringList;
typedef vector<AnswerOption> OptionList;

class Question {
private:
    int id;
    string text;
    OptionList options;
    uint64_t correctMask = 0;

public:
    Question(int id, const string& text, size_t expectedOptions = 8)
        : id(id), text(text) {
        options.reserve(expectedOptions);
    }

    void addOption(const AnswerOption& option) {
        options.push_back(option);
        if (option.isCorrect && option.id >= 1 && option.id < 64) {
            correctMask |= (1ULL << option.id);
        }
    }

    int getId() const { return id; }
    string getText() const { return text; }
    const OptionList& getOptions() const { return options; }

    string getCorrectIdsString() const {
        string res = "";
        for (size_t i = 0; i < options.size(); ++i) {
            if (options[i].isCorrect) {
                if (!res.empty()) res += ", ";
                res += to_string(options[i].id);
            }
        }
        return res;
    }

    bool checkAnswer(const IntList& selectedOptionIds) const {
        if (selectedOptionIds.empty()) return false;

        uint64_t userMask = 0;
        int uniqueSelectedCount = 0;

        for (size_t i = 0; i < selectedOptionIds.size(); ++i) {
            int selectedId = selectedOptionIds[i];
            if (selectedId >= 1 && selectedId < 64) {
                uint64_t bit = (1ULL << selectedId);
                if (userMask & bit) {
                    return false;
                }
                userMask |= bit;
                uniqueSelectedCount++;
            }
            else {
                return false;
            }
        }
        return (uniqueSelectedCount > 0) && (userMask == correctMask);
    }
};

typedef vector<Question> QuestionList;

class Test {
private:
    int id;
    string subjectName;
    string title;
    QuestionList questions;

public:
    Test(int id, const string& subjectName, const string& title)
        : id(id), subjectName(subjectName), title(title) {
    }

    void addQuestion(const Question& question) {
        questions.push_back(question);
    }

    int getId() const { return id; }
    void setId(int newId) { id = newId; }
    string getSubjectName() const { return subjectName; }
    string getTitle() const { return title; }
    const QuestionList& getQuestions() const { return questions; }
};

typedef vector<Test> TestList;
typedef vector<IntList> AnswersMatrix;

class TestResult {
private:
    int score;
    int maxScore;
    double passThreshold = 0.65;

public:
    TestResult(int score, int maxScore) : score(score), maxScore(maxScore) {}

    double getPercentage() const {
        if (maxScore <= 0) return 0.0;
        return (double(score) / maxScore) * 100.0;
    }

    bool isPassed() const {
        if (maxScore <= 0) return false;
        return (double(score) / maxScore) >= passThreshold;
    }

    int getScore() const { return score; }
    int getMaxScore() const { return maxScore; }
};

class Student {
private:
    int id;
    string name;

public:
    Student(int id, const string& name) : id(id), name(name) {}

    TestResult passTest(const Test& test, const AnswersMatrix& userAnswers) const {
        int score = 0;
        const QuestionList& questions = test.getQuestions();
        int maxScore = int(questions.size());

        for (size_t i = 0; i < questions.size() && i < userAnswers.size(); ++i) {
            if (questions[i].checkAnswer(userAnswers[i])) {
                score++;
            }
        }
        return TestResult(score, maxScore);
    }
};

// ==========================================================
// УТИЛИТЫ И ФАЙЛОВОЕ ХРАНИЛИЩЕ
// ==========================================================
string getCurrentDateTime() {
    time_t now = time(nullptr);
    tm ltm;
#ifdef _WIN32
    localtime_s(&ltm, &now);
#else
    localtime_r(&now, &ltm);
#endif
    char buf[32];
    strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M", &ltm);
    return string(buf);
}

IntList parseAnswers(const string& input) {
    IntList result;
    stringstream ss(input);
    int num;
    while (ss >> num) {
        result.push_back(num);
    }
    return result;
}

void saveTestsToFile(const TestList& tests) {
    ofstream out(TESTS_FILE);
    if (!out.is_open()) return;

    out << tests.size() << "\n";
    for (size_t i = 0; i < tests.size(); ++i) {
        const Test& t = tests[i];
        out << t.getId() << "\n" << t.getSubjectName() << "\n" << t.getTitle() << "\n";
        const QuestionList& qs = t.getQuestions();
        out << qs.size() << "\n";
        for (size_t j = 0; j < qs.size(); ++j) {
            const Question& q = qs[j];
            out << q.getId() << "\n" << q.getText() << "\n";
            const OptionList& opts = q.getOptions();
            out << opts.size() << "\n";
            for (size_t k = 0; k < opts.size(); ++k) {
                out << opts[k].id << " " << (opts[k].isCorrect ? 1 : 0) << "\n" << opts[k].text << "\n";
            }
        }
    }
    out.close();
}

bool loadTestsFromFile(TestList& tests) {
    ifstream in(TESTS_FILE);
    if (!in.is_open()) return false;

    tests.clear();
    size_t testCount = 0;
    if (!(in >> testCount)) return false;
    in.ignore();

    for (size_t i = 0; i < testCount; ++i) {
        int tId;
        string subj, title;
        in >> tId;
        in.ignore();
        getline(in, subj);
        getline(in, title);

        Test t(tId, subj, title);
        size_t qCount = 0;
        in >> qCount;
        in.ignore();

        for (size_t j = 0; j < qCount; ++j) {
            int qId;
            string qText;
            in >> qId;
            in.ignore();
            getline(in, qText);

            Question q(qId, qText);
            size_t optCount = 0;
            in >> optCount;
            in.ignore();

            for (size_t k = 0; k < optCount; ++k) {
                int optId, corrFlag;
                string optText;
                in >> optId >> corrFlag;
                in.ignore();
                getline(in, optText);
                q.addOption({ optId, optText, corrFlag == 1 });
            }
            t.addQuestion(q);
        }
        tests.push_back(t);
    }
    in.close();
    return true;
}

void createDefaultTests(TestList& tests) {
    tests.clear();

    Test t1(1, "Программирование на C++", "Основы ООП и памяти");
    Question q1_1(1, "Какой модификатор доступа скрывает поля класса?");
    q1_1.addOption({ 1, "public", false });
    q1_1.addOption({ 2, "private", true });
    q1_1.addOption({ 3, "open", false });
    t1.addQuestion(q1_1);

    Question q1_2(2, "Выберите базовые принципы ООП (несколько вариантов):");
    q1_2.addOption({ 1, "Инкапсуляция", true });
    q1_2.addOption({ 2, "Компиляция", false });
    q1_2.addOption({ 3, "Полиморфизм", true });
    q1_2.addOption({ 4, "Наследование", true });
    t1.addQuestion(q1_2);

    Question q1_3(3, "Метод std::vector для предварительного выделения памяти:");
    q1_3.addOption({ 1, "resize()", false });
    q1_3.addOption({ 2, "reserve()", true });
    q1_3.addOption({ 3, "clear()", false });
    t1.addQuestion(q1_3);

    Test t2(2, "Разработка ПО", "Системы контроля версий (Git)");
    Question q2_1(1, "Команда инициализации нового локального репозитория:");
    q2_1.addOption({ 1, "git start", false });
    q2_1.addOption({ 2, "git init", true });
    q2_1.addOption({ 3, "git push", false });
    t2.addQuestion(q2_1);

    Question q2_2(2, "Какие команды нужны для фиксации и отправки изменений на GitHub?");
    q2_2.addOption({ 1, "git add", true });
    q2_2.addOption({ 2, "git commit", true });
    q2_2.addOption({ 3, "git push", true });
    q2_2.addOption({ 4, "git drop", false });
    t2.addQuestion(q2_2);

    Test t3(3, "Базы данных", "Основы языка SQL");
    Question q3_1(1, "Оператор для выборки данных из таблицы:");
    q3_1.addOption({ 1, "GET", false });
    q3_1.addOption({ 2, "SELECT", true });
    q3_1.addOption({ 3, "EXTRACT", false });
    t3.addQuestion(q3_1);

    tests.push_back(t1);
    tests.push_back(t2);
    tests.push_back(t3);
    saveTestsToFile(tests);
}

void saveResultToLog(const string& studentName, const Test& test, int score, int maxScore, double percent, bool passed) {
    ofstream out(RESULTS_FILE, ios::app);
    if (!out.is_open()) return;
    out << "[" << getCurrentDateTime() << "] Студент: " << studentName
        << " | Предмет: " << test.getSubjectName()
        << " | Тест: " << test.getTitle()
        << " | Балл: " << score << "/" << maxScore
        << " | Процент: " << fixed << setprecision(1) << percent << "%"
        << " | Статус: " << (passed ? "СДАН" : "НЕ СДАН") << "\n";
    out.close();
}

// ==========================================================
// МОДУЛЬНЫЕ ТЕСТЫ (UNIT TESTS)
// ==========================================================
void runUnitTests() {
    cout << "\n=== ЗАПУСК МОДУЛЬНЫХ ТЕСТОВ СИСТЕМЫ «ТЕСТИРОВАНИЕ» ===\n";
    Test test(1, "Программирование на C++", "Тест по ООП");

    Question q1(1, "Модификатор закрытого доступа:");
    q1.addOption({ 1, "public", false });
    q1.addOption({ 2, "private", true });
    q1.addOption({ 3, "protected", false });

    Question q2(2, "Принципы ООП:");
    q2.addOption({ 1, "Инкапсуляция", true });
    q2.addOption({ 2, "Компиляция", false });
    q2.addOption({ 3, "Полиморфизм", true });
    q2.addOption({ 4, "Наследование", true });

    test.addQuestion(q1);
    test.addQuestion(q2);

    assert(q1.checkAnswer({ 2 }) == true);
    cout << "[PASS] TC-01: Один правильный ответ\n";
    assert(q2.checkAnswer({ 4, 1, 3 }) == true);
    cout << "[PASS] TC-02: Множественный выбор в другом порядке\n";
    assert(q2.checkAnswer({ 1, 3 }) == false);
    cout << "[PASS] TC-03: Частично правильный ответ отклонен\n";
    assert(q1.checkAnswer({ 1, 2 }) == false);
    cout << "[PASS] TC-04: Лишний вариант отклонен\n";
    assert(q2.checkAnswer({}) == false);
    cout << "[PASS] TC-05: Пустой ответ обработан корректно\n";
    assert(q2.checkAnswer({ 1, 1 }) == false);
    cout << "[PASS] TC-06: Дубликаты вариантов обработаны корректно\n";
    Student st(101, "Сапьяник К.М.");
    TestResult resPass = st.passTest(test, { {2}, {1, 3, 4} });
    assert(resPass.getScore() == 2 && resPass.isPassed() == true);
    cout << "[PASS] TC-07: Успешное прохождение теста (2/2)\n";
    TestResult resFail = st.passTest(test, { {2}, {1} });
    assert(resFail.getScore() == 1 && resFail.isPassed() == false);
    cout << "[PASS] TC-08: Неуспешное прохождение теста (1/2, 50% < 65%)\n";
    Test emptyTest(2, "Тест", "Пустой тест");
    TestResult resEmpty = st.passTest(emptyTest, {});
    assert(resEmpty.isPassed() == false);
    cout << "[PASS] TC-09: Защита от деления на ноль в пустом тесте\n";
    cout << "Все 9 модульных тестов успешно пройдены!\n";
}
// ==========================================================
// КАБИНЕТ ТЬЮТОРА (CRUD УПРАВЛЕНИЕ ТЕСТАМИ)
// ==========================================================
void createTestFlow(TestList& tests) {
    cin.ignore();
    string subject, title;
    cout << "\n--- СОЗДАНИЕ НОВОГО ТЕСТА ---\n";
    cout << "Введите название предмета: ";
    getline(cin, subject);
    cout << "Введите название теста: ";
    getline(cin, title);
    Test newTest(int(tests.size()) + 1, subject, title);
    int qCount;
    cout << "Сколько вопросов добавить в тест? ";
    cin >> qCount;
    for (int i = 1; i <= qCount; ++i) {
        cin.ignore();
        string qText;
        cout << "\nТекст вопроса #" << i << ": ";
        getline(cin, qText);
        Question q(i, qText);
        int optCount;
        cout << "Количество вариантов ответа: ";
        cin >> optCount;
        cin.ignore();
        StringList optTexts(optCount);
        for (int j = 0; j < optCount; ++j) {
            cout << "  Вариант " << (j + 1) << ": ";
            getline(cin, optTexts[j]);
        }
        cout << "Номера ПРАВИЛЬНЫХ вариантов через пробел (например: 1 3): ";
        string correctLine;
        getline(cin, correctLine);
        IntList correctIds = parseAnswers(correctLine);
        for (int j = 0; j < optCount; ++j) {
            int optId = j + 1;
            bool isCorr = (find(correctIds.begin(), correctIds.end(), optId) != correctIds.end());
            q.addOption({ optId, optTexts[j], isCorr });
        }
        newTest.addQuestion(q);
    }
    tests.push_back(newTest);
    saveTestsToFile(tests);
    cout << "\n[Сохранено] Тест успешно записан в файл " << TESTS_FILE << "!\n";
}
void showTestsWithKeys(const TestList& tests) {
    if (tests.empty()) {
        cout << "\nБаза тестов пуста.\n";
        return;
    }
    cout << "\n=== СПИСОК ВСЕХ ТЕСТОВ И ПРАВИЛЬНЫХ ОТВЕТОВ ===\n";
    for (size_t i = 0; i < tests.size(); ++i) {
        cout << "\n" << i + 1 << ". [" << tests[i].getSubjectName() << "] " << tests[i].getTitle() << "\n";
        const QuestionList& qs = tests[i].getQuestions();
        for (size_t j = 0; j < qs.size(); ++j) {
            cout << "   В" << j + 1 << ": " << qs[j].getText() << "\n";
            const OptionList& opts = qs[j].getOptions();
            for (size_t k = 0; k < opts.size(); ++k) {
                cout << "      " << opts[k].id << ") " << opts[k].text
                    << (opts[k].isCorrect ? "  <-- [ВЕРНЫЙ]" : "") << "\n";
            }
        }
    }
}
void deleteTestFlow(TestList& tests) {
    if (tests.empty()) {
        cout << "\nУдалять нечего: список тестов пуст.\n";
        return;
    }
    cout << "\nДоступные тесты:\n";
    for (size_t i = 0; i < tests.size(); ++i) {
        cout << i + 1 << ". [" << tests[i].getSubjectName() << "] " << tests[i].getTitle() << "\n";
    }
    int idx;
    cout << "Введите номер теста для удаления (0 - отмена): ";
    cin >> idx;
    if (idx >= 1 && idx <= int(tests.size())) {
        string removedName = tests[idx - 1].getTitle();
        tests.erase(tests.begin() + (idx - 1));
        for (size_t i = 0; i < tests.size(); ++i) {
            tests[i].setId(int(i) + 1);
        }
        saveTestsToFile(tests);
        cout << "[Удалено] Тест "" << removedName << "" удален из базы.\n";
    }
}
void tutorMode(TestList& tests) {
    cin.ignore();
    string pass;
    cout << "\nВведите пароль Тьютора : ";
    getline(cin, pass);
    if (pass != TUTOR_PASSWORD) {
        cout << "[Ошибка доступа] Неверный пароль!\n";
        return;
    }
    while (true) {
        cout << "\n--- КАБИНЕТ ТЬЮТОРА ---\n";
        cout << "1. Создать новый тест\n";
        cout << "2. Просмотреть все тесты с ключами ответов\n";
        cout << "3. Удалить тест\n";
        cout << "4. Сбросить базу к 3 стандартным тестам\n";
        cout << "0. Назад в главное меню\n";
        cout << "Ваш выбор: ";
        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }
        if (choice == 1) createTestFlow(tests);
        else if (choice == 2) showTestsWithKeys(tests);
        else if (choice == 3) deleteTestFlow(tests);
        else if (choice == 4) {
            createDefaultTests(tests);
            cout << "[Сброс] Стандартные тесты восстановлены в " << TESTS_FILE << ".\n";
        }
        else if (choice == 0) break;
    }
}
// ==========================================================
// КАБИНЕТ СТУДЕНТА (С РАЗБОРОМ ОШИБОК)
// ==========================================================
void studentMode(const TestList& tests) {
    if (tests.empty()) {
        cout << "\nДоступных тестов пока нет.\n";
        return;
    }
    cin.ignore();
    string studentName;
    cout << "\n--- КАБИНЕТ СТУДЕНТА ---\n";
    cout << "Введите ваше ФИО: ";
    getline(cin, studentName);
    cout << "\nДоступные тесты:\n";
    for (size_t i = 0; i < tests.size(); ++i) {
        cout << i + 1 << ". [" << tests[i].getSubjectName() << "] "
            << tests[i].getTitle() << " (Вопросов: " << tests[i].getQuestions().size() << ")\n";
    }
    int choice;
    cout << "Выберите номер теста: ";
    cin >> choice;
    if (choice < 1 || choice > int(tests.size())) {
        cout << "Ошибка: неверный номер теста.\n";
        return;
    }
    const Test& selectedTest = tests[choice - 1];
    const QuestionList& questions = selectedTest.getQuestions();
    AnswersMatrix allUserAnswers;
    cin.ignore();
    cout << "\n=== ТЕСТИРОВАНИЕ: " << selectedTest.getTitle() << " ===\n";
    cout << "(Если правильных вариантов несколько, введите их номера через пробел)\n";
    for (size_t i = 0; i < questions.size(); ++i) {
        cout << "\nВопрос " << i + 1 << ": " << questions[i].getText() << "\n";
        const OptionList& opts = questions[i].getOptions();
        for (size_t j = 0; j < opts.size(); ++j) {
            cout << "  " << opts[j].id << ") " << opts[j].text << "\n";
        }
        cout << "Ваш ответ: ";
        string ansLine;
        getline(cin, ansLine);
        allUserAnswers.push_back(parseAnswers(ansLine));
    }
    Student student(1, studentName);
    TestResult res = student.passTest(selectedTest, allUserAnswers);
    saveResultToLog(studentName, selectedTest, res.getScore(), res.getMaxScore(), res.getPercentage(), res.isPassed());
    cout << "\n========================================\n";
    cout << "ИТОГОВЫЙ РЕЗУЛЬТАТ\n";
    cout << "Студент: " << studentName << "\n";
    cout << "Предмет: " << selectedTest.getSubjectName() << "\n";
    cout << "Тест:    " << selectedTest.getTitle() << "\n";
    cout << "Баллы:   " << res.getScore() << " из " << res.getMaxScore()
        << " (" << fixed << setprecision(1) << res.getPercentage() << "%)\n";
    cout << "Статус:  " << (res.isPassed() ? "СДАН" : "НЕ СДАН (проходной порог 65%)") << "\n";
    cout << "----------------------------------------\n";
    cout << "РАЗБОР ОТВЕТОВ:\n";
    for (size_t i = 0; i < questions.size(); ++i) {
        bool ok = questions[i].checkAnswer(allUserAnswers[i]);
        cout << "Вопрос " << i + 1 << ": " << (ok ? "[ВЕРНО]" : "[ОШИБКА]")
            << " (Правильные варианты: " << questions[i].getCorrectIdsString() << ")\n";
    }
    cout << "========================================\n";
}
// ==========================================================
// ЖУРНАЛ РЕЗУЛЬТАТОВ И СТАТИСТИКА
// ==========================================================
void resultsMenu() {
    while (true) {
        cout << "\n--- ЖУРНАЛ РЕЗУЛЬТАТОВ И СТАТИСТИКА ---\n";
        cout << "1. Показать все записи журнала\n";
        cout << "2. Найти результаты по фамилии студента\n";
        cout << "3. Общая статистика успеваемости\n";
        cout << "4. Очистить журнал\n";
        cout << "0. Назад в главное меню\n";
        cout << "Ваш выбор: ";
        int ch;
        if (!(cin >> ch)) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }
        if (ch == 0) break;
        if (ch == 4) {
            ofstream out(RESULTS_FILE, ios::trunc);
            out.close();
            cout << "[Очищено] Журнал результатов очищен.\n";
            continue;
        }
        ifstream in(RESULTS_FILE);
        if (!in.is_open()) {
            cout << "Журнал пока пуст.\n";
            continue;
        }
        StringList lines;
        string line;
        while (getline(in, line)) {
            if (!line.empty()) lines.push_back(line);
        }
        in.close();
        if (lines.empty()) {
            cout << "Журнал пока пуст.\n";
            continue;
        }
        if (ch == 1) {
            cout << "\nВсе записи (" << lines.size() << "):\n";
            for (size_t i = 0; i < lines.size(); ++i) cout << lines[i] << "\n";
        }
        else if (ch == 2) {
            cin.ignore();
            string query;
            cout << "Введите фамилию или часть ФИО для поиска: ";
            getline(cin, query);
            int found = 0;
            for (size_t i = 0; i < lines.size(); ++i) {
                if (lines[i].find(query) != string::npos) {
                    cout << lines[i] << "\n";
                    found++;
                }
            }
            if (found == 0) cout << "Записи для "" << query << "" не найдены.\n";
        }
        else if (ch == 3) {
            int total = int(lines.size());
            int passedCount = 0;
            double sumPercent = 0.0;
            for (size_t i = 0; i < lines.size(); ++i) {
                if (lines[i].find("Статус: СДАН") != string::npos) passedCount++;
                size_t pos = lines[i].find("Процент: ");
                if (pos != string::npos) {
                    double p = stod(lines[i].substr(pos + 9));
                    sumPercent += p;
                }
            }
            cout << "\n=== СВОДНАЯ СТАТИСТИКА ===\n";
            cout << "Всего прохождений тестов: " << total << "\n";
            cout << "Успешно сдано:            " << passedCount << " из " << total << "\n";
            cout << "Средний результат:        " << fixed << setprecision(1) << (sumPercent / total) << "%\n";
        }
    }
}
int main() {
    system("chcp 1251 > nul");
    setlocale(LC_ALL, "Russian");
    TestList tests;
    if (!loadTestsFromFile(tests) || tests.empty()) {
        createDefaultTests(tests);
    }
    while (true) {
        cout << "\n========================================\n";
        cout << "  СИСТЕМА «ТЕСТИРОВАНИЕ» (Вариант 11)\n";
        cout << "========================================\n";
        cout << "1. Кабинет Тьютора (управление тестами)\n";
        cout << "2. Кабинет Студента (пройти тест)\n";
        cout << "3. Журнал результатов и статистика\n";
        cout << "4. Запустить модульные тесты (Unit Tests)\n";
        cout << "0. Выход\n";
        cout << "Выберите действие: ";
        int menuChoice;
        if (!(cin >> menuChoice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }
        if (menuChoice == 1) tutorMode(tests);
        else if (menuChoice == 2) studentMode(tests);
        else if (menuChoice == 3) resultsMenu();
        else if (menuChoice == 4) runUnitTests();
        else if (menuChoice == 0) {
            cout << "Завершение работы программы...\n";
            break;
        }
        else cout << "Неизвестный пункт меню.\n";
    }
    return 0;
}
