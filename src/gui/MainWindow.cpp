#include "MainWindow.h"

#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QtConcurrent>

#include "benchmarks/Benchmark.h"
#include "core/MathUtils.h"
#include "core/Primes.h"
#include "core/RSA.h"

// Najvecje 32 bitno stevilo, vec nasa aritmetika ne podpira
static const unsigned long long MAX_32 = 0xFFFFFFFFULL;

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    auto* tabs = new QTabWidget;
    tabs->addTab(createLcgTab(), "LCG");
    tabs->addTab(createPrimeTab(), "Prastevila");
    tabs->addTab(createRsaTab(), "RSA kljuci");
    tabs->addTab(createFileTab(), "Datoteke");
    tabs->addTab(createBenchmarkTab(), "Testi");

    logView = new QPlainTextEdit;
    logView->setReadOnly(true);

    auto* layout = new QVBoxLayout;
    layout->addWidget(tabs);
    layout->addWidget(new QLabel("Izpis:"));
    layout->addWidget(logView);

    auto* central = new QWidget;
    central->setLayout(layout);
    setCentralWidget(central);

    setWindowTitle("Vaja 1 - Prastevila in RSA");
    resize(700, 600);

    log("Delovna mapa: " + QDir::currentPath());
}


void MainWindow::log(const QString& text) {
    logView->appendPlainText(text);
}

// Prebere nenegativno celo stevilo iz polja, ce vnos ni veljaven, prikaze opozorilo
bool MainWindow::readNumber(QLineEdit* edit, const QString& name, unsigned long long max, unsigned long long& out) {
    bool ok = false;
    out = edit->text().trimmed().toULongLong(&ok);

    if (!ok || out > max) {
        QMessageBox::warning(this, "Napacen vnos",
                             name + " mora biti celo stevilo med 0 in " + QString::number(max) + ".");
        return false;
    }

    return true;
}

// Zazene dolgotrajno opravilo v drugi niti, da okno ne zamrzne
// job se izvede v ozadju in vrne besedilo, ki ga nato izpisemo v glavni niti
void MainWindow::runInBackground(QWidget* toDisable, std::function<QString()> job) {
    toDisable->setEnabled(false);
    statusBar()->showMessage("Racunam ...");

    auto* watcher = new QFutureWatcher<QString>(this);

    // finished se sprozi v glavni niti, zato lahko tu varno spreminjamo gradnike
    connect(watcher, &QFutureWatcher<QString>::finished, this, [this, toDisable, watcher] {
        log(watcher->result());
        toDisable->setEnabled(true);
        statusBar()->clearMessage();
        watcher->deleteLater();
    });

    watcher->setFuture(QtConcurrent::run(std::move(job)));
}

QWidget* MainWindow::createLcgTab() {
    auto* xEdit = new QLineEdit("1");
    auto* yEdit = new QLineEdit("100");
    auto* countSpin = new QSpinBox;
    countSpin->setRange(1, 1000);
    countSpin->setValue(10);
    auto* generateBtn = new QPushButton("Generiraj nakljucna stevila");

    auto* histBtn = new QPushButton("Histogram (1 000 000 stevil iz [1, 1000]) -> histogram.csv");

    auto* form = new QFormLayout;
    form->addRow("Spodnja meja x:", xEdit);
    form->addRow("Zgornja meja y:", yEdit);
    form->addRow("Koliko stevil:", countSpin);
    form->addRow(generateBtn);

    auto* box = new QGroupBox("Nakljucna stevila z intervala [x, y]");
    box->setLayout(form);

    auto* layout = new QVBoxLayout;
    layout->addWidget(box);
    layout->addWidget(histBtn);
    layout->addStretch();

    auto* page = new QWidget;
    page->setLayout(layout);

    connect(generateBtn, &QPushButton::clicked, this, [=, this] {
        unsigned long long x, y;
        if (!readNumber(xEdit, "x", MAX_32, x)) return;
        if (!readNumber(yEdit, "y", MAX_32, y)) return;

        if (x > y) {
            QMessageBox::warning(this, "Napacen vnos", "x mora biti manjsi ali enak y.");
            return;
        }

        QStringList numbers;
        for (int i = 0; i < countSpin->value(); i++) {
            numbers << QString::number(lcg.random(x, y));
        }

        log(QString("LCG [%1, %2]: %3").arg(x).arg(y).arg(numbers.join(", ")));
    });

    connect(histBtn, &QPushButton::clicked, this, [=, this] {
        LCG copy = lcg;   // nit v ozadju dobi svojo kopijo generatorja
        runInBackground(page, [copy]() mutable {
            return lcg_test(copy) ? QString("Histogram zapisan v histogram.csv")
                                  : QString("Napaka pri pisanju histogram.csv");
        });
    });

    return page;
}

QWidget* MainWindow::createPrimeTab() {
    auto* methodCombo = new QComboBox;
    methodCombo->addItems({"Naivna metoda", "Miller-Rabin"});
    auto* sSpin = new QSpinBox;
    sSpin->setRange(1, 100);
    sSpin->setValue(10);
    sSpin->setEnabled(false);

    auto* settings = new QFormLayout;
    settings->addRow("Metoda:", methodCombo);
    settings->addRow("Parameter s:", sSpin);

    // Generiranje
    auto* bitsSpin = new QSpinBox;
    bitsSpin->setRange(2, 32);
    bitsSpin->setValue(16);
    auto* generateBtn = new QPushButton("Generiraj prastevilo");

    auto* genForm = new QFormLayout;
    genForm->addRow("Stevilo bitov:", bitsSpin);
    genForm->addRow(generateBtn);
    auto* genBox = new QGroupBox("Generiranje prastevila");
    genBox->setLayout(genForm);

    // Testiranje
    auto* numberEdit = new QLineEdit;
    numberEdit->setPlaceholderText("npr. 65537");
    auto* testBtn = new QPushButton("Testiraj");

    auto* testForm = new QFormLayout;
    testForm->addRow("Stevilo:", numberEdit);
    testForm->addRow(testBtn);
    auto* testBox = new QGroupBox("Ali je stevilo prastevilo?");
    testBox->setLayout(testForm);

    auto* layout = new QVBoxLayout;
    layout->addLayout(settings);
    layout->addWidget(genBox);
    layout->addWidget(testBox);
    layout->addStretch();

    auto* page = new QWidget;
    page->setLayout(layout);

    connect(methodCombo, &QComboBox::currentIndexChanged, this, [sSpin](int index) {
        sSpin->setEnabled(index == 1);
    });

    connect(generateBtn, &QPushButton::clicked, this, [=, this] {
        bool useMR = methodCombo->currentIndex() == 1;
        unsigned long long p = generate_prime(lcg, bitsSpin->value(), useMR, sSpin->value());

        log(QString("%1-bitno prastevilo (%2): %3")
                .arg(bitsSpin->value()).arg(methodCombo->currentText()).arg(p));
    });

    connect(testBtn, &QPushButton::clicked, this, [=, this] {
        unsigned long long p;
        if (!readNumber(numberEdit, "Stevilo", MAX_32, p)) return;

        QString result;
        if (methodCombo->currentIndex() == 0) {
            result = naive_test(p) ? "je prastevilo" : "ni prastevilo";
        } else {
            result = miller_rabin_test(lcg, p, sSpin->value())
                         ? QString("je verjetno prastevilo (s = %1)").arg(sSpin->value())
                         : QString("je sestavljeno stevilo");
        }

        log(QString("%1 %2").arg(p).arg(result));
    });

    return page;
}

QWidget* MainWindow::createRsaTab() {
    auto* bitsSpin = new QSpinBox;
    bitsSpin->setRange(3, 15);   // pri 2 bitih obstaja samo eno prastevilo (3), p != q nikoli ne bi uspel
    bitsSpin->setValue(15);
    auto* methodCombo = new QComboBox;
    methodCombo->addItems({"Naivna metoda", "Miller-Rabin"});
    auto* sSpin = new QSpinBox;
    sSpin->setRange(1, 100);
    sSpin->setValue(10);
    sSpin->setEnabled(false);
    auto* keygenBtn = new QPushButton("Generiraj kljuca -> pubkey.txt, privkey.txt");

    auto* keyForm = new QFormLayout;
    keyForm->addRow("Stevilo bitov p in q:", bitsSpin);
    keyForm->addRow("Metoda:", methodCombo);
    keyForm->addRow("Parameter s:", sSpin);
    keyForm->addRow(keygenBtn);
    auto* keyBox = new QGroupBox("Tvorba kljucev");
    keyBox->setLayout(keyForm);

    // Sifriranje in desifriranje enega stevila
    auto* mEdit = new QLineEdit;
    mEdit->setPlaceholderText("M < n");
    auto* encryptBtn = new QPushButton("Sifriraj (pubkey.txt)");
    auto* cEdit = new QLineEdit;
    cEdit->setPlaceholderText("C < n");
    auto* decryptBtn = new QPushButton("Desifriraj (privkey.txt)");

    auto* encRow = new QHBoxLayout;
    encRow->addWidget(mEdit);
    encRow->addWidget(encryptBtn);
    auto* decRow = new QHBoxLayout;
    decRow->addWidget(cEdit);
    decRow->addWidget(decryptBtn);

    auto* numForm = new QFormLayout;
    numForm->addRow("Sporocilo M:", encRow);
    numForm->addRow("Tajnopis C:", decRow);
    auto* numBox = new QGroupBox("Sifriranje stevil");
    numBox->setLayout(numForm);

    auto* layout = new QVBoxLayout;
    layout->addWidget(keyBox);
    layout->addWidget(numBox);
    layout->addStretch();

    auto* page = new QWidget;
    page->setLayout(layout);

    connect(methodCombo, &QComboBox::currentIndexChanged, this, [sSpin](int index) {
        sSpin->setEnabled(index == 1);
    });

    connect(keygenBtn, &QPushButton::clicked, this, [=, this] {
        bool useMR = methodCombo->currentIndex() == 1;
        RSAKeys keys = generate_keys(lcg, bitsSpin->value(), useMR, sSpin->value());

        if (!save_keys(keys)) {
            log("Napaka pri pisanju datotek s kljucema.");
            return;
        }

        log(QString("Javni kljuc P = (e, n) = (%1, %2)").arg(keys.e).arg(keys.n));
        log(QString("Zasebni kljuc S = (d, n) = (%1, %2)").arg(keys.d).arg(keys.n));
        log("Shranjeno v pubkey.txt in privkey.txt");
    });

    connect(encryptBtn, &QPushButton::clicked, this, [=, this] {
        long long e, n;
        if (!load_key("pubkey.txt", e, n)) {
            log("Ne morem prebrati pubkey.txt, najprej generiraj kljuca.");
            return;
        }

        unsigned long long M;
        if (!readNumber(mEdit, "M", n - 1, M)) return;

        unsigned long long C = modular_exponentiation(M, e, n);
        cEdit->setText(QString::number(C));   // da lahko takoj desifriramo
        log(QString("C = M^e mod n = %1^%2 mod %3 = %4").arg(M).arg(e).arg(n).arg(C));
    });

    connect(decryptBtn, &QPushButton::clicked, this, [=, this] {
        long long d, n;
        if (!load_key("privkey.txt", d, n)) {
            log("Ne morem prebrati privkey.txt, najprej generiraj kljuca.");
            return;
        }

        unsigned long long C;
        if (!readNumber(cEdit, "C", n - 1, C)) return;

        unsigned long long M = modular_exponentiation(C, d, n);
        log(QString("M = C^d mod n = %1^%2 mod %3 = %4").arg(C).arg(d).arg(n).arg(M));
    });

    return page;
}

static QHBoxLayout* fileRow(QWidget* parent, QLineEdit* edit, bool forSaving) {
    auto* browseBtn = new QPushButton("...");
    browseBtn->setFixedWidth(40);

    QObject::connect(browseBtn, &QPushButton::clicked, parent, [=] {
        QString path = forSaving ? QFileDialog::getSaveFileName(parent, "Shrani kot", edit->text())
                                 : QFileDialog::getOpenFileName(parent, "Izberi datoteko", edit->text());
        if (!path.isEmpty()) {
            edit->setText(path);
        }
    });

    auto* row = new QHBoxLayout;
    row->addWidget(edit);
    row->addWidget(browseBtn);
    return row;
}

QWidget* MainWindow::createFileTab() {
    auto* page = new QWidget;

    // Sifriranje
    auto* encIn = new QLineEdit;
    auto* encKey = new QLineEdit("pubkey.txt");
    auto* encOut = new QLineEdit("enc.bin");
    auto* encryptBtn = new QPushButton("Sifriraj datoteko");

    auto* encForm = new QFormLayout;
    encForm->addRow("Vhodna datoteka:", fileRow(page, encIn, false));
    encForm->addRow("Javni kljuc:", fileRow(page, encKey, false));
    encForm->addRow("Izhodna datoteka:", fileRow(page, encOut, true));
    encForm->addRow(encryptBtn);
    auto* encBox = new QGroupBox("Sifriranje (javni kljuc)");
    encBox->setLayout(encForm);

    // Desifriranje
    auto* decIn = new QLineEdit("enc.bin");
    auto* decKey = new QLineEdit("privkey.txt");
    auto* decOut = new QLineEdit("msg.bin");
    auto* decryptBtn = new QPushButton("Desifriraj datoteko");

    auto* decForm = new QFormLayout;
    decForm->addRow("Sifrirana datoteka:", fileRow(page, decIn, false));
    decForm->addRow("Zasebni kljuc:", fileRow(page, decKey, false));
    decForm->addRow("Izhodna datoteka:", fileRow(page, decOut, true));
    decForm->addRow(decryptBtn);
    auto* decBox = new QGroupBox("Desifriranje (zasebni kljuc)");
    decBox->setLayout(decForm);

    auto* layout = new QVBoxLayout;
    layout->addWidget(encBox);
    layout->addWidget(decBox);
    layout->addStretch();
    page->setLayout(layout);

    connect(encryptBtn, &QPushButton::clicked, this, [=, this] {
        long long e, n;
        if (!load_key(encKey->text().toStdString(), e, n)) {
            log("Ne morem prebrati javnega kljuca: " + encKey->text());
            return;
        }

        // Poti preberemo zdaj, v glavni niti; nit v ozadju ne sme brati gradnikov
        std::string in = encIn->text().toStdString();
        std::string out = encOut->text().toStdString();

        runInBackground(page, [in, out, e, n] {
            return encrypt_file(in, out, e, n)
                       ? QString("Sifrirano: %1 -> %2").arg(QString::fromStdString(in), QString::fromStdString(out))
                       : QString("Napaka pri sifriranju (preveri poti).");
        });
    });

    connect(decryptBtn, &QPushButton::clicked, this, [=, this] {
        long long d, n;
        if (!load_key(decKey->text().toStdString(), d, n)) {
            log("Ne morem prebrati zasebnega kljuca: " + decKey->text());
            return;
        }

        std::string in = decIn->text().toStdString();
        std::string out = decOut->text().toStdString();

        runInBackground(page, [in, out, d, n] {
            return decrypt_file(in, out, d, n)
                       ? QString("Desifrirano: %1 -> %2").arg(QString::fromStdString(in), QString::fromStdString(out))
                       : QString("Napaka pri desifriranju (preveri poti).");
        });
    });

    return page;
}

QWidget* MainWindow::createBenchmarkTab() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout;

    // Vsak test dobi kopijo generatorja, ker tece v drugi niti
    auto addTest = [&](const QString& text, const QString& file, std::function<bool(LCG)> test) {
        auto* btn = new QPushButton(text + " -> " + file);
        layout->addWidget(btn);

        connect(btn, &QPushButton::clicked, this, [=, this] {
            LCG copy = lcg;
            runInBackground(page, [=] {
                return test(copy) ? "Rezultat zapisan v " + file
                                  : "Napaka pri pisanju " + file;
            });
        });
    };

    addTest("Cas tvorbe prastevil (4 - 32 bitov)", "timing.csv",
            [](LCG g) { return prime_generation_timing_test(g); });
    addTest("Cas Miller-Rabin glede na s (1 - 20)", "timing_s.csv",
            [](LCG g) { return miller_rabin_s_timing_test(g); });
    addTest("Cas tvorbe RSA kljucev (3 - 15 bitov)", "timing_keygen.csv",
            [](LCG g) { return keygen_timing_test(g); });
    addTest("Cas sifriranja / desifriranja", "timing_crypt.csv",
            [](LCG g) { return crypt_timing_test(g); });

    layout->addStretch();
    page->setLayout(layout);
    return page;
}