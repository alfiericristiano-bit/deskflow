/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * ANDRITZ-SALICO: Olivetti KU-0108 vendor HID switch integration.
 */

#pragma once

#if defined(_WIN32)

#include <QWidget>

class Ku0108HidSwitch final : public QWidget
{
public:
  explicit Ku0108HidSwitch(QWidget *parent = nullptr);

protected:
  bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;

private:
  void processRawInput(void *rawInputHandle);
  bool m_cutDown = false;
  bool m_pasteDown = false;
};

#endif
