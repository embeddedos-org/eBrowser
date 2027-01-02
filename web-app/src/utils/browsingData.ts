import { useEffect } from 'react';
import { db } from '@/utils/database';
import { useBrowserStore, type Toast } from '@/store/browserStore';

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
    // Wait for all of them, so that none is still being deleted when the result is shown
    const results = await Promise.allSettled(names.map(name => caches.delete(name)));
    if (results.some(result => result.status === 'rejected')) throw new Error('A cache could not be deleted');
  },
  Passwords: () => db.passwords.clear(),
};

export type BrowsingData = keyof typeof CLEAR;
export const BROWSING_DATA = Object.keys(CLEAR) as BrowsingData[];

/** ['History', 'Cache', 'Passwords'] as "History, cache and passwords" */
export function listBrowsingData(kinds: BrowsingData[]): string {
  const text = kinds.join(', ').replace(/, (\w+)$/, ' and $1');
  return text.charAt(0) + text.slice(1).toLowerCase();
}

export const NOT_CLEARED =
  'Cookies, form data and site permissions are kept by the browser that runs eBrowser. Clear them in its settings.';

const CLEARED_EVENT = 'browsing-data-cleared';

/** Deletes these kinds of data. One that fails does not stop the others: the message names what is gone and what is not. */
export async function clearBrowsingData(kinds: BrowsingData[] = BROWSING_DATA): Promise<Pick<Toast, 'type' | 'message'>> {
  const results = await Promise.allSettled(kinds.map(async kind => {
    await CLEAR[kind]();
    window.dispatchEvent(new CustomEvent(CLEARED_EVENT, { detail: kind }));
  }));
  const cleared = kinds.filter((_, i) => results[i].status === 'fulfilled');
  const failed = kinds.filter(kind => !cleared.includes(kind));
  if (!failed.length) return { type: 'success', message: `${listBrowsingData(cleared)} cleared` };
  const message = `${listBrowsingData(failed)} could not be cleared`;
  return { type: 'error', message: cleared.length ? `${message}. ${listBrowsingData(cleared)} cleared.` : message };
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
