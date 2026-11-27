#include <QJsonDocument>
#include <QTest>

#include "minecraft/auth/MinecraftAccount.h"

class ElyByAccountTest : public QObject {
    Q_OBJECT
   private slots:
    void savesAndLoadsElyByAccount()
    {
        const auto account = MinecraftAccount::createBlankElyBy("someone@example.com", "not-a-real-password", "123456");
        const auto json = account->saveToJson();

        QCOMPARE(json.value("type").toString(), QString("ElyBy"));

        // Credentials are runtime-only and must never be persisted.
        const auto serialized = QJsonDocument(json).toJson();
        QVERIFY(!serialized.contains("not-a-real-password"));
        QVERIFY(!serialized.contains("123456"));

        const auto loaded = MinecraftAccount::loadFromJsonV3(json);
        QVERIFY(loaded);
        QVERIFY(loaded->accountType() == AccountType::ElyBy);
        QCOMPARE(loaded->typeString(), QString("mojang"));
        QVERIFY(!loaded->accountData()->yggdrasilToken.extra.value("clientToken").toString().isEmpty());
    }
};

QTEST_GUILESS_MAIN(ElyByAccountTest)
#include "ElyByAccount_test.moc"
