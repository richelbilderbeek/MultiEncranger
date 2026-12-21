// Tests all classes and dialogs, used to measure the code coverage
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <QApplication>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "multiencrangermaindialog.h"
#include "multiencrangermenudialog.h"
#include "qtmultiencrangermaindialog.h"
#include "qtmultiencrangermenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

std::string read_file(const std::string& filename)
{
  std::ifstream f(filename);
  return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

void test_main_dialog()
{
  ribi::ToolMultiEncrangerMainDialog d;
  check(d.GetKey() == 0, "The default key is zero");
  d.SetKey(42);
  check(d.GetKey() == 42, "SetKey");
  const std::string text = "Hello\nWorld";
  d.SetPlainText(text);
  d.Encrypt();
  const std::string encrypted = d.GetEncryptedText();
  check(encrypted.size() == text.size(), "The encrypted text has the length of the plain text");
  check(encrypted != text, "Encrypt");
  d.SetPlainText("");
  d.SetEncryptedText(encrypted);
  d.Deencrypt();
  check(d.GetPlainText() == text, "Deencrypt");
}

void test_menu_dialog()
{
  ribi::MultiEncrangerMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"MultiEncranger", arg} ) == 0, "Command-line argument " + arg);
  }
  const std::string source = "multiencranger_test_source.txt";
  const std::string encrypted = "multiencranger_test_encrypted.txt";
  const std::string deencrypted = "multiencranger_test_deencrypted.txt";
  {
    std::ofstream f(source);
    f << "Hello\nWorld\n";
  }
  check(d.Execute( {"MultiEncranger"} ) == 1, "Without arguments, show the help");
  check(d.Execute( {"MultiEncranger", "-s", "absent.txt"} ) == 1, "Absent source file");
  check(d.Execute( {"MultiEncranger", "-s", source} ) == 1, "No target file");
  check(d.Execute( {"MultiEncranger", "-s", source, "-t", encrypted, "-k", "x"} ) == 1, "Invalid key");
  check(d.Execute( {"MultiEncranger", "-s", source, "-t", encrypted, "-k", "1"} ) == 1, "Neither encrypt nor deencrypt");
  check(d.Execute( {"MultiEncranger", "-s", source, "-t", encrypted, "-e", "-d"} ) == 1, "Both encrypt and deencrypt");
  check(d.Execute( {"MultiEncranger", "--source", source, "--target", encrypted, "--key", "1", "--encrypt"} ) == 0, "Encrypt");
  check(d.Execute( {"MultiEncranger", "-s", encrypted, "-t", deencrypted, "-k", "1", "--deencrypt"} ) == 0, "Deencrypt");
  check(read_file(encrypted) != read_file(source), "The encrypted file differs from the source");
  check(read_file(deencrypted) == read_file(source), "The deencrypted file equals the source");
  for (const std::string& filename: {source, encrypted, deencrypted}) { std::remove(filename.c_str()); }
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_main_dialog()
{
  ribi::QtToolMultiEncrangerMainDialog d;
  QPlainTextEdit * const plaintext = d.findChild<QPlainTextEdit*>("edit_plaintext");
  QPlainTextEdit * const encrypted = d.findChild<QPlainTextEdit*>("edit_encrypted_text");
  d.findChild<QSpinBox*>("box_key")->setValue(7);
  plaintext->setPlainText("Hello\nWorld");
  d.findChild<QPushButton*>("button_encrypt")->click();
  check(encrypted->toPlainText() != "Hello\nWorld", "Encrypt");
  plaintext->clear();
  d.findChild<QPushButton*>("button_deencrypt")->click();
  check(plaintext->toPlainText() == "Hello\nWorld", "Deencrypt");
}

void test_qt_menu_dialog()
{
  ribi::QtMultiEncrangerMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_main_dialog();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
