import { isTauri } from '@tauri-apps/api/core';

export const nativeClipboard = isTauri();

export async function writeNativeClipboard(text: string): Promise<void> {
  const { writeText } = await import('@tauri-apps/plugin-clipboard-manager');
  await writeText(text);
}
