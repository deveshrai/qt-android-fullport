// Copyright (C) 2026 Quarry contributors
// SPDX-License-Identifier: GPL-3.0-only WITH Qt-GPL-exception-1.0

// Pull Latest Version (sources/qtc/src/plugins/git/gitupdate.cpp) against real repositories.

#include "conflicttext.h"
#include "gitupdate.h"
#include <QtTest>
using namespace Git::Internal;
using R = GitUpdate::Result;
static const QString gitExe = QStandardPaths::findExecutable("git");

// Every test makes a server, a colleague's clone (a) and ours (b), and pulls in ours.
class tst_GitUpdate : public QObject {
    Q_OBJECT
    QTemporaryDir *t = nullptr;
    QString srv, a, b;
    QProcessEnvironment env() {
        auto e = QProcessEnvironment::systemEnvironment();
        return e;
    }
    QString sh(const QString &dir, const QString &cmd, bool must = true) {
        QProcess p;
        p.setWorkingDirectory(dir);
        p.setProcessChannelMode(QProcess::MergedChannels);
        p.start("/bin/sh", {"-c", cmd});
        p.waitForFinished(30000);
        const QString o = p.readAll();
        if (must && p.exitCode())
            qWarning() << "FAILED" << cmd << o;
        return o.trimmed();
    }
    void put(const QString &f, const QByteArray &d) {
        QFile x(f);
        QVERIFY(x.open(QIODevice::WriteOnly));
        x.write(d);
    }
    QByteArray get(const QString &f) {
        QFile x(f);
        if (!x.open(QIODevice::ReadOnly))
            return "<none>";
        return x.readAll();
    }
    void server(const QString &cmd) {
        sh(a, cmd + " && git add -A && git commit -qm 'server change' && git push -qf origin HEAD");
    }
    QString status() { return sh(b, "git status --porcelain"); }
    int stashes() {
        const QString s = sh(b, "git stash list");
        return s.isEmpty() ? 0 : s.count('\n') + 1;
    }
    bool state() { return QFile::exists(b + "/.git/quarry-update"); }
    void resolveAll(const QByteArray &with) {
        for (const QString &f : GitUpdate::unmerged(gitExe, b, env())) {
            put(b + '/' + f, with);
            sh(b, "git add -f -- '" + f + "'");
        }
    }
private slots:
    void initTestCase() {
        static QTemporaryDir h;
        qputenv("HOME", h.path().toUtf8());
        qputenv("GIT_CONFIG_NOSYSTEM", "1");
        qputenv("GIT_CONFIG_GLOBAL", (h.path() + "/gc").toUtf8());
        put(h.path() + "/gc",
            "[user]\nname=T\nemail=t@example.com\n[init]\ndefaultBranch=main\n[protocol \"file\"]\nallow=always\n");
    }
    void init() {
        t = new QTemporaryDir;
        srv = t->path() + "/srv.git";
        a = t->path() + "/a";
        b = t->path() + "/b c"; // a space
        sh(t->path(),
           "git init -q --bare srv.git && git clone -q srv.git a 2>/dev/null; cd a; seq 1 20 > f.txt; echo x > g.txt; git add .; git commit -qm one; git push -q; cd ..; git clone -q srv.git 'b c'");
    }
    void cleanup() { delete t; }

    void upToDate() {
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::UpToDate);
        QVERIFY(!state());
    }
    void fastForward() {
        server("echo new > n.txt");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QCOMPARE(u.commits.size(), 1);
        QCOMPARE(u.commits[0].subject, "server change");
        QCOMPARE(u.commits[0].author, "T");
        QCOMPARE(get(b + "/n.txt"), "new\n");
        QVERIFY(!u.hadChanges);
        QVERIFY(!state());
    }
    void cleanLocalChanges() { // unstaged, staged, added, deleted, untracked: all come back as they were
        server("perl -pi -e 's/^20$/twenty/' f.txt");
        sh(b,
           "perl -pi -e 's/^1$/one/' f.txt; echo y > g.txt; git add g.txt; echo z >> g.txt; echo q > new.txt; git add new.txt; echo u > untracked.txt");
        const QString before = status();
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QVERIFY(u.hadChanges);
        QCOMPARE(status(), before);
        const QByteArray f = get(b + "/f.txt");
        QVERIFY(f.startsWith("one\n") && f.endsWith("twenty\n"));
        QCOMPARE(get(b + "/g.txt"), "y\nz\n");
        QCOMPARE(sh(b, "git show :g.txt"), "y");
        QCOMPARE(stashes(), 0);
        QVERIFY(!state());
    }
    void conflictWithEdits_data() {
        QTest::addColumn<bool>("undo");
        QTest::newRow("resolve") << false;
        QTest::newRow("undo") << true;
    }
    void conflictWithEdits() {
        QFETCH(bool, undo);
        server("perl -pi -e 's/^5$/five-server/' f.txt; echo theirs > way.txt; echo w > 'sp ace.txt'");
        sh(b,
           "perl -pi -e 's/^5$/five-mine/' f.txt; echo mine > way.txt; echo m > 'sp ace.txt'; echo y > g.txt; git add g.txt; echo way.txt > .git/info/exclude; git stash list");
        const QString before = status(), head = sh(b, "git rev-parse HEAD");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Conflicts);
        QVERIFY(!u.mineIsOurs);
        QVERIFY(u.canUndo);
        QCOMPARE(GitUpdate::unmerged(gitExe, b, env()), (QStringList{"f.txt", "sp ace.txt", "way.txt"}));
        const QString text = arrangeConflicts(get(b + "/f.txt"), u.mineIsOurs, "Mine", "Server's");
        const auto c = findConflicts(text);
        QCOMPARE(c.size(), 1);
        QCOMPARE(c[0].first, "five-mine\n");
        QCOMPARE(c[0].second, "five-server\n");
        if (undo) {
            QCOMPARE(u.undo(), R::Undone);
            QCOMPARE(status(), before);
            QCOMPARE(sh(b, "git rev-parse HEAD"), head);
            QCOMPARE(get(b + "/way.txt"), "mine\n");
            QVERIFY(get(b + "/f.txt").contains("five-mine"));
        } else {
            resolveAll("both\n");
            QCOMPARE(u.resolved(), R::Updated);
            QCOMPARE(status(), "M f.txt\n M g.txt\n M \"sp ace.txt\"\n M way.txt");
            QCOMPARE(u.commits.size(), 1);
            QCOMPARE(get(b + "/way.txt"), "both\n");
        }
        QCOMPARE(stashes(), 0);
        QVERIFY(!state());
    }
    void diverged() {
        server("echo s > s.txt");
        sh(b, "echo l > l.txt; git add l.txt; git commit -qm local; echo e >> g.txt");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QCOMPARE(u.ownCommits, 1);
        QCOMPARE(u.commits.size(), 1);
        QCOMPARE(sh(b, "git rev-list --count --merges HEAD"), "1");
        QCOMPARE(sh(b, "git log -1 --format=%B"), "Merge remote-tracking branch 'origin/main'");
        QCOMPARE(status(), "M g.txt");
    }
    void divergedConflicts_data() {
        QTest::addColumn<bool>("rebase");
        QTest::addColumn<bool>("undo");
        QTest::newRow("merge") << false << false;
        QTest::newRow("merge undo") << false << true;
        QTest::newRow("rebase") << true << false;
        QTest::newRow("rebase undo") << true << true;
    }
    void divergedConflicts() {
        QFETCH(bool, rebase);
        QFETCH(bool, undo); // two own commits and an edit, all on the same line
        server("perl -pi -e 's/^5$/S/' f.txt");
        sh(b,
           "perl -pi -e 's/^5$/L1/' f.txt; git commit -qam l1; perl -pi -e 's/^L1$/L2/' f.txt; git commit -qam l2; perl -pi -e 's/^L2$/L3/' f.txt; echo u > u.txt");
        if (rebase)
            sh(b, "git config pull.rebase true");
        const QString before = status(), head = sh(b, "git rev-parse HEAD");
        GitUpdate u(gitExe, b, env());
        R r = u.run();
        QCOMPARE(r, R::Conflicts);
        QCOMPARE(u.mineIsOurs, !rebase);
        {
            const auto c = findConflicts(arrangeConflicts(get(b + "/f.txt"), u.mineIsOurs, "Mine", "Server's"));
            QCOMPARE(c.size(), 1);
            QCOMPARE(c[0].first, rebase ? "L1\n" : "L2\n");
            QCOMPARE(c[0].second, "S\n");
        }
        if (undo) {
            QCOMPARE(u.undo(), R::Undone);
            QCOMPARE(sh(b, "git rev-parse HEAD"), head);
            QCOMPARE(status(), before);
            QVERIFY(get(b + "/f.txt").contains("L3"));
        } else {
            int n = 0;
            while (r == R::Conflicts && ++n < 6) {
                resolveAll("resolved " + QByteArray::number(n) + "\n");
                r = u.resolved();
            }
            QCOMPARE(r, R::Updated);
            QCOMPARE(n, rebase ? 3 : 2);
            QCOMPARE(status(), "M f.txt\n?? u.txt");
            QCOMPARE(sh(b, "git merge-base --is-ancestor origin/main HEAD && echo ok"), "ok");
            QVERIFY(!sh(b, "git log -3 --format=%B").contains("# Conf"));
            QCOMPARE(u.commits.size(), 1);
        }
        QCOMPARE(stashes(), 0);
        QVERIFY(!state());
    }
    void rebaseNothingLeft() {
        server("perl -pi -e 's/^5$/S/' f.txt");
        sh(b, "git config branch.main.rebase true; perl -pi -e 's/^5$/L/' f.txt; git commit -qam l");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Conflicts);
        sh(b, "git checkout --ours f.txt; git add f.txt");
        QCOMPARE(u.resolved(), R::Updated);
        QCOMPARE(sh(b, "git rev-parse HEAD"), sh(b, "git rev-parse origin/main"));
    }
    void forcePushed() {
        server("echo two > g.txt");
        sh(b, "git pull -q");
        sh(a, "echo other > g.txt; git add -A; git commit -q --amend -m amended; git push -qf");
        sh(b, "echo e >> f.txt");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QVERIFY(u.rewritten);
        QCOMPARE(get(b + "/g.txt"), "other\n");
        QCOMPARE(status(), "M f.txt");
        QCOMPARE(stashes(), 0);
    }
    void shallow() {
        server("echo 2 > g.txt");
        sh(t->path(), "rm -rf 'b c'; git clone -q --depth 1 file://" + srv + " 'b c'");
        server("echo 3 > g.txt");
        sh(b, "echo l > l.txt; git add .; git commit -qm l");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QCOMPARE(get(b + "/g.txt"), "3\n");
    }
    void shallowForcePushed() {
        server("echo 2 > g.txt");
        sh(t->path(), "rm -rf 'b c'; git clone -q --depth 1 file://" + srv + " 'b c'");
        sh(a, "echo 9 > g.txt; git commit -qa --amend -m x; git push -qf");
        sh(b, "echo l > l.txt; git add .; git commit -qm l");
        GitUpdate u(gitExe, b, env());
        const R r = u.run();
        QCOMPARE(r, R::Conflicts);
        resolveAll("9\n");
        QCOMPARE(u.resolved(), R::Updated);
    }
    void shallowReplaced() {
        server("echo 2 > g.txt");
        sh(t->path(), "rm -rf 'b c'; git clone -q --depth 1 file://" + srv + " 'b c'");
        sh(a, "echo 9 > g.txt; git commit -qa --amend -m x; git push -qf");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QVERIFY(u.rewritten);
        QCOMPARE(get(b + "/g.txt"), "9\n");
    }
    void detached() {
        sh(b, "git checkout -q --detach");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Failed);
        QVERIFY(u.message.contains("stays at one version"));
    }
    void noServer() {
        sh(b, "git remote remove origin");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Failed);
        QVERIFY(u.message.contains("isn't connected"));
    }
    void noBranchThere() {
        sh(b, "git checkout -qb mine");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Failed);
        QVERIFY(u.message.contains("no branch"));
    }
    void noIdentity() {
        server("echo s > s.txt");
        sh(b, "echo l > l.txt; git add l.txt; git commit -qm l; echo d >> g.txt");
        auto e = env();
        e.insert("GIT_CONFIG_GLOBAL", "/dev/null");
        sh(b, "git config user.useConfigOnly true");
        GitUpdate u(gitExe, b, e);
        QCOMPARE(u.run(), R::NeedsIdentity);
        QCOMPARE(status(), "M g.txt");
        sh(b, "git config user.name N; git config user.email n@example.com");
        QCOMPARE(u.run(), R::Updated);
    }
    void offline() {
        sh(b, "git remote set-url origin http://127.0.0.1:9/x.git");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Failed);
        QVERIFY2(u.message.contains("reach the server"), qPrintable(u.message));
    }
    void deleteConflicts() {
        server("git rm -q g.txt");
        sh(b, "echo mine > g.txt");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Conflicts);
        QCOMPARE(sh(b, "git ls-files -u | cut -d' ' -f3 | cut -f1 | tr -d '\\n'"), "13");
        QCOMPARE(u.undo(), R::Undone);
        QCOMPARE(get(b + "/g.txt"), "mine\n");
        QCOMPARE(status(), "M g.txt");
    }
    void later_data() {
        QTest::addColumn<int>("what");
        QTest::newRow("resolve") << 0;
        QTest::newRow("by hand") << 1;
    }
    void later() {
        QFETCH(int, what); // left with conflicts, Quarry closed, gone on with a new object
        server("perl -pi -e 's/^5$/S/' f.txt");
        sh(b, "perl -pi -e 's/^5$/M/' f.txt");
        {
            GitUpdate u(gitExe, b, env());
            QCOMPARE(u.run(), R::Conflicts);
        }
        QVERIFY(state());
        QCOMPARE(stashes(), 1);
        if (what == 1) {
            resolveAll("hand\n");
            GitUpdate u(gitExe, b, env());
            QCOMPARE(u.run(), R::UpToDate);
            QCOMPARE(get(b + "/f.txt"), "hand\n");
            QCOMPARE(stashes(), 1);
            QVERIFY(!state());
            return;
        }
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Conflicts);
        QVERIFY(!u.canUndo);
        QVERIFY(!u.mineIsOurs);
        resolveAll("r\n");
        QCOMPARE(u.resolved(), R::Updated);
        QCOMPARE(stashes(), 0);
        QCOMPARE(status(), "M f.txt");
    }
    void laterMerge() { // left in the merge with changes set aside; merge committed in the terminal, the changes
                        // come back
        server("perl -pi -e 's/^5$/S/' f.txt");
        sh(b, "perl -pi -e 's/^5$/M/' f.txt; git commit -qam m; echo e > g.txt");
        {
            GitUpdate u(gitExe, b, env());
            QCOMPARE(u.run(), R::Conflicts);
        }
        resolveAll("r\n");
        sh(b, "git commit -qm merged");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::UpToDate);
        QVERIFY(u.hadChanges);
        QCOMPARE(get(b + "/g.txt"), "e\n");
        QCOMPARE(stashes(), 0);
    }
    void laterMergeUndo() {
        server("perl -pi -e 's/^5$/S/' f.txt");
        sh(b, "perl -pi -e 's/^5$/M/' f.txt; git commit -qam m; echo e > g.txt");
        {
            GitUpdate u(gitExe, b, env());
            QCOMPARE(u.run(), R::Conflicts);
        }
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Conflicts);
        QVERIFY(u.canUndo);
        QCOMPARE(u.undo(), R::Undone);
        QCOMPARE(status(), "M g.txt");
        QCOMPARE(stashes(), 0);
    }
    void killedAfterStash() { // the worst moment: changes set aside, nothing else done
        server("echo n > n.txt");
        sh(b, "echo e > g.txt");
        {
            GitUpdate u(gitExe, b, env());
            QCOMPARE(u.run(), R::Updated);
        }
        sh(b,
           "git reset -q --hard HEAD~1; echo e > g.txt; git stash push -q -m 'Quarry: changes before pulling, X'; printf '{\"old\":\"'$(git rev-parse HEAD)'\",\"phase\":\"update\",\"stash\":\"Quarry: changes before pulling, X\"}' > .git/quarry-update");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QCOMPARE(get(b + "/g.txt"), "e\n");
        QCOMPARE(get(b + "/n.txt"), "n\n");
        QCOMPARE(stashes(), 0);
    }
    void otherOperation() {
        sh(b,
           "git checkout -qb x; echo 1 > g.txt; git commit -qam x; git checkout -q main; echo 2 > g.txt; git commit -qam y; git merge x",
           false);
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::OtherOperation);
    }
    void ownStashUntouched() {
        server("echo n > n.txt");
        sh(b, "echo s > g.txt; git stash -q; echo e > g.txt");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QCOMPARE(stashes(), 1);
        QCOMPARE(get(b + "/g.txt"), "e\n");
    }
    void submodule() {
        sh(t->path(),
           "git init -q sub; cd sub; echo 1 > s; git add .; git commit -qm s; cd ../a; git submodule --quiet add ../sub sub; git commit -qm addsub; git push -q; cd '../b c'; git pull -q; git submodule --quiet update --init");
        sh(t->path(),
           "cd sub; echo 2 > s; git commit -qam 2; cd ../a/sub; git pull -q; cd ..; git commit -qam bump; git push -q");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QCOMPARE(get(b + "/sub/s"), "2\n");
        QVERIFY(u.warning.isEmpty());
    }
    void emptyClone() {
        sh(t->path(),
           "rm -rf srv.git a 'b c'; git init -q --bare srv.git; git clone -q srv.git 'b c' 2>/dev/null; git clone -q srv.git a 2>/dev/null; cd a; echo 1 > g; git add .; git commit -qm 1; git push -q");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Updated);
        QCOMPARE(get(b + "/g"), "1\n");
    }
    void hookFails() {
        server("perl -pi -e 's/^5$/S/' f.txt");
        sh(b,
           "echo l > l; git add l; git commit -qm l; echo e > g.txt; printf '#!/bin/sh\\necho \"error: no merges\" >&2\\nexit 1\\n' > .git/hooks/pre-merge-commit; chmod +x .git/hooks/pre-merge-commit");
        const QString before = status(), h = sh(b, "git rev-parse HEAD");
        GitUpdate u(gitExe, b, env());
        QCOMPARE(u.run(), R::Failed);
        QVERIFY(u.intact);
        QVERIFY2(u.message.contains("no merges"), qPrintable(u.message));
        QCOMPARE(status(), before);
        QCOMPARE(sh(b, "git rev-parse HEAD"), h);
        QCOMPARE(stashes(), 0);
    }

    void text() {
        const QString d3 =
            "a\n<<<<<<< Updated upstream\ns\n||||||| base\no\n=======\nm1\nm2\n>>>>>>> Stashed changes\nz\n=======\n<<<<<<< HEAD\n=======\nonly\n>>>>>>> x";
        const auto c = findConflicts(d3);
        QCOMPARE(c.size(), 2);
        QCOMPARE(c[0].first, "s\n");
        QCOMPARE(c[0].second, "m1\nm2\n");
        QCOMPARE(c[1].first, "");
        QCOMPARE(c[1].second, "only\n");
        QCOMPARE(c[1].end, int(d3.size()));
        const QString n = arrangeConflicts(d3, false, "Mine", "Server's");
        QVERIFY(n.startsWith(
            "a\n<<<<<<< Mine\nm1\nm2\n=======\ns\n>>>>>>> Server's\nz\n=======\n<<<<<<< Mine\nonly\n=======\n>>>>>>> Server's"));
        QCOMPARE(arrangeConflicts(n, false, "Mine", "Server's"), n);
        QCOMPARE(arrangeConflicts(n, true, "Mine", "Server's"), n);
        QVERIFY(findConflicts("title\n=======\ntext\n>>>>>>>>> quote\n<<<<<<<<< no\n").isEmpty());
        for (const QByteArray &x : {QByteArray("a\r\nb\r\n"),
                                    QByteArray("\xEF\xBB\xBF"
                                               "a\n"),
                                    QByteArray("caf\xe9\n"), QByteArray("\xc3\xa9\xc2\xa0x"), QByteArray()}) {
            const auto f = ConflictFile::fromBytes(x);
            QCOMPARE(f.toBytes(f.text), x);
            QVERIFY(!f.text.contains('\r'));
        }
    }
};
QTEST_GUILESS_MAIN(tst_GitUpdate)
#include "tst_gitupdate.moc"
