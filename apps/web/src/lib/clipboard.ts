import { nativeClipboard, writeNativeClipboard } from '@someterm/transport-tauri/clipboard';

/** Canvas and terminal selections have no DOM range in some browser engines. */
export function copyText(text: string): void {
  if (nativeClipboard) { void writeNativeClipboard(text).catch(() => copyInBrowser(text)); return; }
  copyInBrowser(text);
}

function copyInBrowser(text: string): void {
  const focused = document.activeElement;
  const field = document.createElement('textarea');
  field.value = text;
  field.style.cssText = 'position:fixed;left:-9999px;top:0;opacity:0';
  document.body.append(field);
  field.select();
  let copied = false;
  try {
    copied = document.execCommand('copy');
  } finally {
    field.remove();
    if (focused instanceof HTMLElement) focused.focus({ preventScroll: true });
  }
  if (!copied && navigator.clipboard?.writeText) void navigator.clipboard.writeText(text).catch(() => {});
}
