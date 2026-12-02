/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * ANDRITZ-SALICO: Olivetti KU-0108 vendor HID switch integration.
 */

#include "Ku0108HidSwitch.h"

#if defined(Q_OS_WIN)

#include "base/Log.h"
#include "deskflow/ipc/CoreIpcServer.h"

#include <windows.h>

#include <vector>

Ku0108HidSwitch::Ku0108HidSwitch(QWidget *parent) : QWidget(parent)
{
  setAttribute(Qt::WA_NativeWindow);
  setAttribute(Qt::WA_DontShowOnScreen);

  RAWINPUTDEVICE device{};
  device.usUsagePage = 0xFF00;
  device.usUsage = 0x0001;
  device.dwFlags = RIDEV_INPUTSINK;
  device.hwndTarget = reinterpret_cast<HWND>(winId());

  if (!RegisterRawInputDevices(&device, 1, sizeof(device))) {
    LOG_WARN("KU-0108 HID registration failed: %lu", GetLastError());
    return;
  }

  LOG_INFO("KU-0108 HID switch listener registered on ANDRITZ");
}

bool Ku0108HidSwitch::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
  Q_UNUSED(eventType);
  Q_UNUSED(result);

  auto *msg = static_cast<MSG *>(message);
  if (msg != nullptr && msg->message == WM_INPUT) {
    processRawInput(reinterpret_cast<void *>(msg->lParam));
  }

  return false;
}

void Ku0108HidSwitch::processRawInput(void *rawInputHandle)
{
  UINT size = 0;
  if (GetRawInputData(
          reinterpret_cast<HRAWINPUT>(rawInputHandle), RID_INPUT, nullptr, &size,
          sizeof(RAWINPUTHEADER)) == static_cast<UINT>(-1) ||
      size < sizeof(RAWINPUTHEADER)) {
    return;
  }

  std::vector<BYTE> buffer(size);
  if (GetRawInputData(
          reinterpret_cast<HRAWINPUT>(rawInputHandle), RID_INPUT, buffer.data(), &size,
          sizeof(RAWINPUTHEADER)) != size) {
    return;
  }

  const auto *raw = reinterpret_cast<const RAWINPUT *>(buffer.data());
  if (raw->header.dwType != RIM_TYPEHID) {
    return;
  }

  // Match only the tested Olivetti/Chicony vendor-defined collection.
  UINT chars = 0;
  GetRawInputDeviceInfoW(raw->header.hDevice, RIDI_DEVICENAME, nullptr, &chars);
  if (chars == 0) {
    return;
  }

  std::vector<wchar_t> devicePath(chars + 1, L'\0');
  if (GetRawInputDeviceInfoW(raw->header.hDevice, RIDI_DEVICENAME, devicePath.data(), &chars) ==
      static_cast<UINT>(-1)) {
    return;
  }

  const QString path = QString::fromWCharArray(devicePath.data());
  if (!path.contains(QStringLiteral("VID_04F2&PID_0111&MI_01&COL03"), Qt::CaseInsensitive)) {
    return;
  }

  const RAWHID &hid = raw->data.hid;
  if (hid.dwSizeHid != 2 || hid.dwCount == 0) {
    return;
  }

  for (DWORD i = 0; i < hid.dwCount; ++i) {
    const BYTE *report = hid.bRawData + (i * hid.dwSizeHid);
    if (report[0] != 0x02) {
      continue;
    }

    if (report[1] == 0x00) {
      m_cutDown = false;
      m_pasteDown = false;
    } else if (report[1] == 0x01 && !m_cutDown) {
      m_cutDown = true;
      LOG_INFO("KU-0108 TAGLIA: requesting Deskflow switch to MLTD26090024");
      Q_EMIT deskflow::core::ipc::CoreIpcServer::instance().switchToComputerRequested(
          QStringLiteral("MLTD26090024"));
    } else if (report[1] == 0x02 && !m_pasteDown) {
      m_pasteDown = true;
      LOG_INFO("KU-0108 INCOLLA: requesting Deskflow switch to PC-16");
      Q_EMIT deskflow::core::ipc::CoreIpcServer::instance().switchToComputerRequested(
          QStringLiteral("PC-16"));
    }
  }
}

#endif
