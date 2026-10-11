#include <catch2/catch_test_macros.hpp>

#include <QTextCursor>
#include <QTextCharFormat>

#include "qt/algorithm/QtHash.h"
#include "helper/ApplicationHelper.h"

#include <iostream>

using namespace dtp;

TEST_CASE("QtHash - hashArray is 64 lowercase hex chars", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument doc("hello world");

    QByteArray hash = hashArray(doc);

    REQUIRE(hash.size() == 64);  // sha256 = 32 bytes = 64 hex chars
    for (char c : hash) {
        bool isHex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        REQUIRE(isHex);
    }
}

TEST_CASE("QtHash - hashArray matches sha256 of toHtml", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument doc("some text");

    QByteArray expected = QCryptographicHash::hash(doc.toHtml().toUtf8(), QCryptographicHash::Sha256).toHex();

    REQUIRE(hashArray(doc) == expected);
}

TEST_CASE("QtHash - hashString equals hashArray", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument doc("some text");

    std::cout << "DDD= " << hashString(doc).toStdString() << std::endl;

    REQUIRE(hashString(doc) == QString::fromUtf8(hashArray(doc)));
}

TEST_CASE("QtHash - same content gives same hash", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument a("identical");
    QTextDocument b("identical");

    REQUIRE(hashArray(a) == hashArray(b));
    REQUIRE(hashString(a) == hashString(b));
}

TEST_CASE("QtHash - hash is stable across calls", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument doc("stable");

    REQUIRE(hashArray(doc) == hashArray(doc));
}

TEST_CASE("QtHash - different text gives different hash", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument a("first");
    QTextDocument b("second");

    REQUIRE(hashArray(a) != hashArray(b));
}

TEST_CASE("QtHash - empty document hashes", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument empty;
    QTextDocument nonEmpty("x");

    REQUIRE(hashArray(empty).size() == 64);
    REQUIRE(hashArray(empty) != hashArray(nonEmpty));
}

TEST_CASE("QtHash - formatting change alters hash", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument plain("formatted");
    QTextDocument bold("formatted");

    QTextCursor cursor(&bold);
    cursor.select(QTextCursor::Document);
    QTextCharFormat format;
    format.setFontWeight(QFont::Bold);
    cursor.mergeCharFormat(format);

    REQUIRE(plain.toPlainText() == bold.toPlainText());
    REQUIRE(hashArray(plain) != hashArray(bold));
}

TEST_CASE("QtHash - editing document changes hash", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument doc("before");
    QByteArray before = hashArray(doc);

    doc.setPlainText("after");

    REQUIRE(hashArray(doc) != before);
}

TEST_CASE("QtHash - non-ASCII text hashes consistently", "[QtHash]") {
    auto app = createTestApplicationShared();
    QTextDocument a(QString::fromUtf8("Grüße, 世界"));
    QTextDocument b(QString::fromUtf8("Grüße, 世界"));
    QTextDocument c(QString::fromUtf8("Grusse, 世界"));

    REQUIRE(hashArray(a) == hashArray(b));
    REQUIRE(hashArray(a) != hashArray(c));
}
