import { db } from '@/utils/database';
import { useBrowserStore } from '@/store/browserStore';

/** Deletes one kind of browsing data. The keys are the names on the privacy page. */
const CLEAR = {
  History: async () => {
    await db.history.clear();
    useBrowserStore.setState({ recentlyClosed: [] });
  },
  Cookies: () => db.cookies.clear(),
  Cache: async () => {
    if (!('caches' in window)) return;
    // The precache holds the files of eBrowser itself, for use without a connection
    const names = (await caches.keys()).filter(name => !name.includes('precache'));
    await Promise.all(names.map(name => caches.delete(name)));
  },
  Passwords: () => db.passwords.clear(),
  'Form Data': () => db.searchSuggestions.clear(),
  'Site Data': () => db.sitePermissions.clear(),
};

export type BrowsingData = keyof typeof CLEAR;
export const BROWSING_DATA = Object.keys(CLEAR) as BrowsingData[];

export async function clearBrowsingData(kinds: BrowsingData[] = BROWSING_DATA): Promise<void> {
  await Promise.all(kinds.map(kind => CLEAR[kind]()));
}
