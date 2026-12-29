import { useEffect } from 'react';
import { db } from '@/utils/database';
import { useBrowserStore } from '@/store/browserStore';

/**
 * Deletes one kind of browsing data. The keys are the names on the privacy page.
 * Only what eBrowser keeps itself is listed: the cookies, form data and permissions
 * of sites belong to the browser that runs eBrowser, and a page cannot delete them.
 */
const CLEAR = {
  History: async () => {
    await db.history.clear();
    useBrowserStore.setState({ recentlyClosed: [] });
  },
  Cache: async () => {
    if (!('caches' in window)) return;
    // The precache holds the files of eBrowser itself, for use without a connection
    const names = (await caches.keys()).filter(name => !name.includes('precache'));
    await Promise.all(names.map(name => caches.delete(name)));
  },
  Passwords: () => db.passwords.clear(),
};

export type BrowsingData = keyof typeof CLEAR;
export const BROWSING_DATA = Object.keys(CLEAR) as BrowsingData[];
export const ALL_BROWSING_DATA = 'History, cache and passwords';
export const NOT_CLEARED =
  'Cookies, form data and site permissions are kept by the browser that runs eBrowser. Clear them in its settings.';

const CLEARED_EVENT = 'browsing-data-cleared';

export async function clearBrowsingData(kinds: BrowsingData[] = BROWSING_DATA): Promise<void> {
  await Promise.all(kinds.map(async kind => {
    await CLEAR[kind]();
    window.dispatchEvent(new CustomEvent(CLEARED_EVENT, { detail: kind }));
  }));
}

/** Calls onCleared when this kind of data is deleted. Pages in other tabs stay mounted with what they loaded. */
export function useBrowsingDataCleared(kind: BrowsingData, onCleared: () => void): void {
  useEffect(() => {
    const listener = (e: Event) => {
      if ((e as CustomEvent<BrowsingData>).detail === kind) onCleared();
    };
    window.addEventListener(CLEARED_EVENT, listener);
    return () => window.removeEventListener(CLEARED_EVENT, listener);
  }, [kind, onCleared]);
}
