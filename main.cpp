#include <QApplication>
#include <QMainWindow>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVector>
#include <QStackedWidget>
#include <QRadioButton>
#include <QButtonGroup>
#include <QTimer>
#include <QMessageBox>
#include <QScrollArea>
#include <QTextBrowser>
#include <QMap>
#include <algorithm>
#include <random>
#include <chrono>

// ============================= // التنسيق الجمالي // =============================
QString appStyle = R"(
    QWidget {
        background-color: #1e1e2f;
        color: white;
        font-family: 'Segoe UI', sans-serif;
        font-size: 16px;
    }
    QPushButton {
        background-color: #3a86ff;
        border-radius: 10px;
        padding: 12px;
        color: white;
        font-weight: bold;
        min-width: 150px;
    }
    QPushButton:hover { background-color: #265df2; }
    QPushButton:disabled {
        background-color: #444466;
        color: #888888;
    }
    QLineEdit {
        background-color: #2a2a40;
        border: 2px solid #3a86ff;
        border-radius: 8px;
        padding: 10px;
        color: white;
        min-width: 280px;
    }
    QLineEdit:focus { border-color: #7b61ff; }
    QLabel#uniTitle  { font-size: 32px; font-weight: bold; color: #ffffff; }
    QLabel#codeHub   { font-size: 14px; color: #3a86ff; font-weight: bold; margin: 10px; }
    QLabel#quizTitle { font-size: 20px; color: #3a86ff; font-weight: bold; margin-bottom: 10px; }
    QLabel#subTitle  { font-size: 16px; color: #aaaacc; }
    QTextBrowser {
        background-color: #2a2a40;
        border: 2px solid #3a86ff;
        border-radius: 10px;
        padding: 14px;
        color: #e0e0ff;
        font-size: 14px;
    }
    QScrollArea { border: none; background-color: transparent; }
    QScrollBar:vertical {
        background: #2a2a40;
        width: 8px;
        border-radius: 4px;
    }
    QScrollBar::handle:vertical {
        background: #3a86ff;
        border-radius: 4px;
    }
    QRadioButton {
        background: #2a2a40;
        padding: 15px;
        border-radius: 8px;
        spacing: 10px;
    }
    QRadioButton:hover { background: #33334d; }
    QRadioButton::indicator { width: 18px; height: 18px; }
)";

// ============================= // نظام المصادقة // =============================
// Valid students: Name -> Student ID
const QMap<QString, QString> VALID_STUDENTS = {
    {"Said Mohamed",  "25030071"},
    {"Seif Mousa",    "25030057"},
    {"Ahmed Maged",   "25030423"},
    {"Sherif Ghaly",  "25030442"}
};

// ============================= // نموذج السؤال // =============================
struct MistakeEntry {
    QString questionText;
    QString studentAnswer;   // text of the chosen option
    QString correctAnswer;   // text of the correct option
};

class Question {
    QString text, opts[4];
    int correct;
public:
    Question() : correct(0) {}
    Question(QString t, QString o[], int c) : text(t), correct(c) {
        for (int i = 0; i < 4; i++) opts[i] = o[i];
    }
    QString getText()        const { return text; }
    QString getOpt(int i)   const { return opts[i]; }
    int     getCorrectIdx() const { return correct; }
    bool    isCorrect(int i) const { return i == correct; }
};

// ============================= // النافذة الرئيسية // =============================
class MainWindow : public QMainWindow {
    Q_OBJECT

    // --- Widgets ---
    QStackedWidget *stack;
    QWidget        *loginPage, *menuPage, *quizPage, *resultPage;
    QLineEdit      *nameIn, *idIn;
    QLabel         *qLabel, *tLabel, *currentQuizHeader;
    QLabel         *scoreLabel, *studentLabel;
    QRadioButton   *radios[4];
    QButtonGroup   *group;
    QTextBrowser   *reviewBrowser;
    QTimer         *timer;

    // --- Quiz Data ---
    QVector<Question> quiz1Pool;   // full 20-question pool
    QVector<Question> quiz2Pool;

    QVector<Question>  activeQuestions;   // 10 randomly selected
    QVector<Question> *currentPoolPtr;   // points to the chosen pool

    // --- Session State ---
    int     currentIdx = 0;
    int     score      = 0;
    int     timeLeft   = 15;
    QString activeQuizName;
    QString loggedInStudent;
    QVector<MistakeEntry> mistakes;

public:
    MainWindow() {
        stack = new QStackedWidget;
        setCentralWidget(stack);
        setStyleSheet(appStyle);
        setWindowTitle("Innovation University – Exam Portal");
        resize(720, 870);

        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &MainWindow::updateTimer);

        loadAllQuizzes();
        setupLogin();
        setupMenu();
        setupQuizPage();
        setupResult();

        stack->setCurrentWidget(loginPage);
    }

    // ========================= loadAllQuizzes ========================= //
    void loadAllQuizzes() {
        // ---------- Quiz 1 – 20 questions ----------
        auto add1 = [&](QString t, QString o[], int c) {
            quiz1Pool.append(Question(t, o, c));
        };

        { QString o[] = {"Functions only", "Concept of 'objects'", "Top-down procedures", "Language-specific feature"};
            add1("OOP is best described as a paradigm based on:", o, 1); }
        { QString o[] = {"SQL", "Prolog", "Java", "HTML"};
            add1("Which is an imperative programming language?", o, 2); }
        { QString o[] = {"Declarative", "Object-based", "Inline", "Functional"};
            add1("Procedural Programming is also known as:", o, 2); }
        { QString o[] = {"How tasks are done", "Listing commands", "What they want to achieve", "Using loops"};
            add1("In declarative programming, programmers focus on:", o, 2); }
        { QString o[] = {"Bottom-up", "Encapsulation", "Step-by-step instructions", "Focus on messages"};
            add1("Characteristic of procedural programming:", o, 2); }
        { QString o[] = {"Organize using objects", "No rules", "Make PC faster", "Only numbers"};
            add1("What is one main idea of OOP?", o, 0); }
        { QString o[] = {"Instance", "Blueprint", "Variable", "Method"};
            add1("A class in OOP is a:", o, 1); }
        { QString o[] = {"Function", "Student", "Loop", "Method"};
            add1("Example of an object in Student Housing:", o, 1); }
        { QString o[] = {"Student s1 = new Student();", "Student s1;", "New Student = s1;", "Student s1();"};
            add1("Correct way to define s1 from class Student in C++:", o, 1); }
        { QString o[] = {"Data fields and methods", "Only methods", "Only variables", "Loops"};
            add1("A class contains:", o, 0); }
        { QString o[] = {"Hiding internal details", "Using functions", "Writing comments", "Compiling code"};
            add1("Encapsulation in OOP means:", o, 0); }
        { QString o[] = {"int", "float", "string", "bool"};
            add1("Which data type stores whole numbers in C++?", o, 0); }
        { QString o[] = {"cout", "print", "write", "output"};
            add1("In C++, output to console is done using:", o, 0); }
        { QString o[] = {"A copy of a class", "A function inside main", "A blueprint for objects", "A global variable"};
            add1("What is a class in C++?", o, 2); }
        { QString o[] = {"public, private, protected", "open, closed, hidden", "global, local, extern", "static, dynamic, const"};
            add1("Access specifiers in C++ are:", o, 0); }
        { QString o[] = {"Same name, same parameters", "Same name, different parameters", "Different name, same body", "No parameters allowed"};
            add1("Function overloading means:", o, 1); }
        { QString o[] = {"new", "malloc", "create", "alloc"};
            add1("Keyword used to dynamically allocate memory in C++:", o, 0); }
        { QString o[] = {"delete", "free", "remove", "clear"};
            add1("To release dynamically allocated memory in C++ use:", o, 0); }
        { QString o[] = {"::","->", ".", "*"};
            add1("Operator used to access a member via a pointer:", o, 1); }
        { QString o[] = {"It cannot have methods", "It can only hold integers", "It groups variables of different types", "It is identical to an array"};
            add1("Which statement about a struct in C++ is TRUE?", o, 2); }

        // ---------- Quiz 2 – 20 questions ----------
        auto add2 = [&](QString t, QString o[], int c) {
            quiz2Pool.append(Question(t, o, c));
        };

        { QString o[] = {":", ".", "->", "*"};
            add2("Operator to access structure members via object in C++:", o, 1); }
        { QString o[] = {"Implementation details", "Model hiding unnecessary details", "Debugging tool", "An instance"};
            add2("Which best describes abstraction?", o, 1); }
        { QString o[] = {"Declare variables", "Create structure declaration", "Initialize values", "Assign values"};
            add2("What must be done FIRST when using a structure?", o, 1); }
        { QString o[] = {"Same type only", "By index only", "Different types allowed", "Cannot be initialized"};
            add2("Which is TRUE about structures?", o, 2); }
        { QString o[] = {"Fills skipped members with zero", "Crashes the program", "Causes a compiler error", "Assigns random values"};
            add2("Skipping a middle member in an initialization list causes:", o, 0); }
        { QString o[] = {"A function that returns nothing", "A function called automatically when object is created", "A global function", "A static method"};
            add2("A constructor in C++ is:", o, 1); }
        { QString o[] = {"Constructor", "Destructor", "Overloader", "Initializer"};
            add2("Which function is called automatically when an object goes out of scope?", o, 1); }
        { QString o[] = {"Inheritance", "Encapsulation", "Polymorphism", "Abstraction"};
            add2("The ability of a class to acquire properties of another class is called:", o, 0); }
        { QString o[] = {"private", "public", "protected", "static"};
            add2("Which access specifier allows access only within the class?", o, 0); }
        { QString o[] = {"virtual", "override", "abstract", "final"};
            add2("Keyword used to allow method overriding in C++:", o, 0); }
        { QString o[] = {"Compile-time polymorphism", "Run-time polymorphism", "Data hiding", "Multiple inheritance"};
            add2("Virtual functions enable:", o, 1); }
        { QString o[] = {"struct", "class", "enum", "union"};
            add2("Which keyword defines a structure in C++?", o, 0); }
        { QString o[] = {"A derived class", "A base class", "A template", "An interface"};
            add2("In inheritance, the parent class is also called:", o, 1); }
        { QString o[] = {"Reusing code from another class", "Creating objects", "Overloading operators", "Defining macros"};
            add2("What is the main purpose of inheritance?", o, 0); }
        { QString o[] = {"One class, multiple names", "One interface, multiple implementations", "Multiple loops", "Multiple files"};
            add2("Polymorphism means:", o, 1); }
        { QString o[] = {"public:", "public ;", "PUBLIC:", "Public:"};
            add2("Correct syntax for a public access specifier in C++:", o, 0); }
        { QString o[] = {"Template class", "Abstract class", "Derived class", "Friend class"};
            add2("A class with at least one pure virtual function is a:", o, 1); }
        { QString o[] = {"= 0", "= null", "= virtual", "= abstract"};
            add2("A pure virtual function is declared by appending:", o, 0); }
        { QString o[] = {"friend", "extern", "inline", "static"};
            add2("Keyword that gives a function access to private members of a class:", o, 0); }
        { QString o[] = {"Use this-> pointer", "Not possible", "Redeclare the variable", "Cast the type"};
            add2("To distinguish a member variable from a parameter with the same name inside a method:", o, 0); }
    }

    // ========================= setupLogin ========================= //
    void setupLogin() {
        loginPage = new QWidget;
        QVBoxLayout *mainL = new QVBoxLayout(loginPage);
        mainL->setContentsMargins(40, 20, 40, 20);

        // Top bar
        QHBoxLayout *topL = new QHBoxLayout;
        QLabel *ch = new QLabel("Code Hub"); ch->setObjectName("codeHub");
        topL->addWidget(ch); topL->addStretch();
        mainL->addLayout(topL);

        mainL->addStretch();

        QLabel *title = new QLabel("Innovation University");
        title->setObjectName("uniTitle");
        mainL->addWidget(title, 0, Qt::AlignCenter);

        QLabel *sub = new QLabel("Student Exam Portal");
        sub->setObjectName("subTitle");
        mainL->addWidget(sub, 0, Qt::AlignCenter);

        mainL->addSpacing(30);

        // Separator line
        QFrame *line = new QFrame;
        line->setFrameShape(QFrame::HLine);
        line->setStyleSheet("color: #3a86ff; background-color: #3a86ff; max-height: 1px;");
        mainL->addWidget(line);
        mainL->addSpacing(20);

        // Fields
        nameIn = new QLineEdit; nameIn->setPlaceholderText("Full Name  (e.g. Said Mohamed)");
        idIn   = new QLineEdit; idIn->setPlaceholderText("Student ID (e.g. 25030071)");
        idIn->setEchoMode(QLineEdit::Normal);

        mainL->addWidget(nameIn, 0, Qt::AlignCenter);
        mainL->addSpacing(10);
        mainL->addWidget(idIn,   0, Qt::AlignCenter);
        mainL->addSpacing(20);

        QPushButton *btn = new QPushButton("Login to Portal");
        btn->setMinimumWidth(200);
        mainL->addWidget(btn, 0, Qt::AlignCenter);

        // Hint
        mainL->addSpacing(16);
        QLabel *hint = new QLabel("Authorized students only. Contact your instructor for access.");
        hint->setStyleSheet("color: #666699; font-size: 13px;");
        mainL->addWidget(hint, 0, Qt::AlignCenter);

        mainL->addStretch();

        connect(btn, &QPushButton::clicked, [=] {
            QString name = nameIn->text().trimmed();
            QString id   = idIn->text().trimmed();
            if (VALID_STUDENTS.contains(name) && VALID_STUDENTS.value(name) == id) {
                loggedInStudent = name;
                studentLabel->setText("Welcome, " + name);
                stack->setCurrentWidget(menuPage);
            } else {
                QMessageBox::warning(this, "Access Denied",
                                     "Student not recognized.\n\nPlease check your name and Student ID.");
            }
        });

        stack->addWidget(loginPage);
    }

    // ========================= setupMenu ========================= //
    void setupMenu() {
        menuPage = new QWidget;
        QVBoxLayout *l = new QVBoxLayout(menuPage);
        l->setContentsMargins(40, 20, 40, 20);
        l->setSpacing(16);

        QHBoxLayout *topL = new QHBoxLayout;
        QLabel *ch = new QLabel("Code Hub"); ch->setObjectName("codeHub");
        topL->addWidget(ch); topL->addStretch();
        l->addLayout(topL);

        l->addStretch();

        studentLabel = new QLabel("Welcome, Student");
        studentLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #ffffff;");
        l->addWidget(studentLabel, 0, Qt::AlignCenter);

        QLabel *sub = new QLabel("Select a quiz to begin. 10 random questions · 15 seconds each");
        sub->setObjectName("subTitle");
        l->addWidget(sub, 0, Qt::AlignCenter);

        l->addSpacing(30);

        QPushButton *btn1 = new QPushButton("▶  Start Quiz 1 – OOP Fundamentals");
        QPushButton *btn2 = new QPushButton("▶  Start Quiz 2 – Structures & Advanced OOP");
        btn1->setMinimumWidth(340); btn2->setMinimumWidth(340);

        l->addWidget(btn1, 0, Qt::AlignCenter);
        l->addWidget(btn2, 0, Qt::AlignCenter);

        l->addStretch();

        QPushButton *logoutBtn = new QPushButton("Logout");
        logoutBtn->setStyleSheet("background-color: #444466; color: #aaaacc; min-width: 100px;");
        l->addWidget(logoutBtn, 0, Qt::AlignRight);

        connect(btn1, &QPushButton::clicked, [=] { startQuiz("Quiz 1 – OOP Fundamentals",     &quiz1Pool); });
        connect(btn2, &QPushButton::clicked, [=] { startQuiz("Quiz 2 – Structures & Advanced OOP", &quiz2Pool); });
        connect(logoutBtn, &QPushButton::clicked, [=] {
            nameIn->clear(); idIn->clear();
            stack->setCurrentWidget(loginPage);
        });

        stack->addWidget(menuPage);
    }

    // ========================= startQuiz ========================= //
    void startQuiz(QString name, QVector<Question> *pool) {
        activeQuizName   = name;
        currentPoolPtr   = pool;
        currentIdx       = 0;
        score            = 0;
        mistakes.clear();

        // -- Randomly pick 10 out of 20 --
        QVector<int> indices(pool->size());
        std::iota(indices.begin(), indices.end(), 0);
        unsigned seed = (unsigned)std::chrono::system_clock::now().time_since_epoch().count();
        std::shuffle(indices.begin(), indices.end(), std::default_random_engine(seed));
        indices.resize(10);

        activeQuestions.clear();
        for (int idx : indices)
            activeQuestions.append(pool->at(idx));

        showQuestion();
        stack->setCurrentWidget(quizPage);
    }

    // ========================= setupQuizPage ========================= //
    void setupQuizPage() {
        quizPage = new QWidget;
        QVBoxLayout *l = new QVBoxLayout(quizPage);
        l->setContentsMargins(30, 16, 30, 16);
        l->setSpacing(10);

        QHBoxLayout *topL = new QHBoxLayout;
        QLabel *ch = new QLabel("Code Hub"); ch->setObjectName("codeHub");
        topL->addWidget(ch); topL->addStretch();
        l->addLayout(topL);

        currentQuizHeader = new QLabel; currentQuizHeader->setObjectName("quizTitle");
        l->addWidget(currentQuizHeader, 0, Qt::AlignCenter);

        tLabel = new QLabel;
        tLabel->setStyleSheet("font-size: 20px; color: #ff4757; font-weight: bold;");
        l->addWidget(tLabel, 0, Qt::AlignCenter);

        qLabel = new QLabel;
        qLabel->setWordWrap(true);
        qLabel->setStyleSheet(
            "font-size: 18px; background: rgba(255,255,255,12); "
            "padding: 20px; border-radius: 10px; border: 1px solid #33334d;"
            );
        l->addWidget(qLabel);

        group = new QButtonGroup(this);
        for (int i = 0; i < 4; i++) {
            radios[i] = new QRadioButton;
            radios[i]->setStyleSheet(
                "QRadioButton { background: #2a2a40; padding: 13px; border-radius: 8px; }"
                "QRadioButton:hover { background: #33334d; }"
                "QRadioButton::checked { background: #3d3d66; border: 2px solid #3a86ff; }"
                );
            group->addButton(radios[i], i);
            l->addWidget(radios[i]);
        }

        l->addSpacing(8);
        QPushButton *next = new QPushButton("Confirm & Next →");
        next->setMinimumWidth(200);
        l->addWidget(next, 0, Qt::AlignCenter);

        connect(next, &QPushButton::clicked, this, &MainWindow::nextQuestion);
        stack->addWidget(quizPage);
    }

    // ========================= setupResult ========================= //
    void setupResult() {
        resultPage = new QWidget;
        QVBoxLayout *l = new QVBoxLayout(resultPage);
        l->setContentsMargins(30, 16, 30, 20);
        l->setSpacing(12);

        QHBoxLayout *topL = new QHBoxLayout;
        QLabel *ch = new QLabel("Code Hub"); ch->setObjectName("codeHub");
        topL->addWidget(ch); topL->addStretch();
        l->addLayout(topL);

        scoreLabel = new QLabel;
        scoreLabel->setStyleSheet("font-size: 26px; font-weight: bold; color: #ffffff;");
        scoreLabel->setAlignment(Qt::AlignCenter);
        l->addWidget(scoreLabel, 0, Qt::AlignCenter);

        // Review section
        QLabel *reviewTitle = new QLabel("📋  Mistake Review");
        reviewTitle->setStyleSheet("font-size: 17px; font-weight: bold; color: #3a86ff; margin-top: 12px;");
        l->addWidget(reviewTitle);

        reviewBrowser = new QTextBrowser;
        reviewBrowser->setOpenExternalLinks(false);
        reviewBrowser->setMinimumHeight(300);
        l->addWidget(reviewBrowser, 1);

        QPushButton *menuBtn = new QPushButton("← Return to Menu");
        menuBtn->setMinimumWidth(180);
        l->addWidget(menuBtn, 0, Qt::AlignCenter);

        connect(menuBtn, &QPushButton::clicked, [=] { stack->setCurrentWidget(menuPage); });

        stack->addWidget(resultPage);
    }

    // ========================= showQuestion ========================= //
    void showQuestion() {
        timeLeft = 15;
        timer->start(1000);
        currentQuizHeader->setText(activeQuizName);

        const Question &q = activeQuestions.at(currentIdx);
        qLabel->setText(
            QString("<b>Question %1 / %2</b><br><br>%3")
                .arg(currentIdx + 1)
                .arg(activeQuestions.size())
                .arg(q.getText())
            );

        group->setExclusive(false);
        for (int i = 0; i < 4; i++) {
            radios[i]->setText(q.getOpt(i));
            radios[i]->setChecked(false);
        }
        group->setExclusive(true);
        tLabel->setText("Time Left: 15s");
    }

    // ========================= updateTimer ========================= //
    void updateTimer() {
        if (timeLeft <= 0) {
            nextQuestion();
            return;
        }
        tLabel->setText("Time Left: " + QString::number(timeLeft) + "s");
        timeLeft--;
    }

    // ========================= nextQuestion ========================= //
    void nextQuestion() {
        timer->stop();

        const Question &q = activeQuestions.at(currentIdx);
        int chosen = group->checkedId();   // -1 if nothing selected

        if (chosen != -1 && q.isCorrect(chosen)) {
            score++;
        } else {
            // Record mistake
            MistakeEntry me;
            me.questionText  = q.getText();
            me.studentAnswer = (chosen == -1) ? "⏰ No answer (time expired)"
                                              : q.getOpt(chosen);
            me.correctAnswer = q.getOpt(q.getCorrectIdx());
            mistakes.append(me);
        }

        currentIdx++;
        if (currentIdx < activeQuestions.size()) {
            showQuestion();
        } else {
            showResult();
        }
    }

    // ========================= showResult ========================= //
    void showResult() {
        int total = activeQuestions.size();
        double pct = (double)score / total * 100.0;
        QString grade;
        QString gradeColor;
        if      (pct >= 90) { grade = "Excellent ★★★"; gradeColor = "#2ed573"; }
        else if (pct >= 70) { grade = "Good ★★";       gradeColor = "#ffa502"; }
        else if (pct >= 50) { grade = "Pass ★";         gradeColor = "#ff6b35"; }
        else                { grade = "Fail";            gradeColor = "#ff4757"; }

        scoreLabel->setText(
            QString("%1\n\nScore: %2 / %3    (%4%)\n%5")
                .arg(activeQuizName)
                .arg(score).arg(total)
                .arg((int)pct)
                .arg(grade)
            );
        scoreLabel->setStyleSheet(
            QString("font-size: 22px; font-weight: bold; color: %1;").arg(gradeColor)
            );

        // -- Build review HTML --
        if (mistakes.isEmpty()) {
            reviewBrowser->setHtml(
                "<p style='color:#2ed573; font-size:16px; text-align:center;'>"
                "🎉 Perfect score! No mistakes to review.</p>"
                );
        } else {
            QString html = "<html><body style='font-family:Segoe UI,sans-serif; color:#e0e0ff;'>";
            html += QString("<p style='color:#ff4757;'>You made <b>%1</b> mistake(s):</p>").arg(mistakes.size());

            for (int i = 0; i < mistakes.size(); i++) {
                const MistakeEntry &m = mistakes[i];
                html += QString(
                            "<div style='background:#33334d; border-radius:8px; padding:12px; margin-bottom:10px; "
                            "border-left:4px solid #ff4757;'>"
                            "<p><b style='color:#aaaaff;'>Q%1:</b> %2</p>"
                            "<p>❌ <b style='color:#ff6b81;'>Your answer:</b> %3</p>"
                            "<p>✅ <b style='color:#2ed573;'>Correct answer:</b> %4</p>"
                            "</div>"
                            ).arg(i + 1)
                            .arg(m.questionText.toHtmlEscaped())
                            .arg(m.studentAnswer.toHtmlEscaped())
                            .arg(m.correctAnswer.toHtmlEscaped());
            }
            html += "</body></html>";
            reviewBrowser->setHtml(html);
        }

        stack->setCurrentWidget(resultPage);
    }
};

// ========================= main ========================= //
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}

#include "main.moc"