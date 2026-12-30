import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { act, fireEvent, render, screen, waitFor } from '@testing-library/react';
import '@/i18n/config';
import Sidebar from '../Sidebar';
import HistoryPage from './HistoryPage';
import NewTabPage from './NewTabPage';
import PasswordsPage from './PasswordsPage';
import PrivacyPage from './PrivacyPage';
import SettingsPage from './SettingsPage';
import { db, historyDB, passwordDB } from '@/utils/database';
import { clearBrowsingData } from '@/utils/browsingData';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

const TABLES = ['history', 'passwords'] as const;
const cleared = () => TABLES.filter(name => vi.mocked(db[name].clear).mock.calls.length > 0);
const ALL_CLEARED = { type: 'success', message: 'History, cache and passwords cleared' };
const deleteCache = vi.fn(async () => true);

beforeEach(() => {
  for (const name of TABLES) vi.spyOn(db[name], 'clear').mockResolvedValue(undefined as never);
  vi.stubGlobal('caches', { keys: async () => ['google-fonts-cache', 'workbox-precache-v2'], delete: deleteCache });
  vi.stubGlobal('confirm', vi.fn(() => true));
  store().closeAllTabs();
});

afterEach(() => {
  vi.restoreAllMocks();
  vi.unstubAllGlobals();
  deleteCache.mockClear();
});

describe('clearing browsing data', () => {
  it('deletes the chosen kind of data', async () => {
    render(<PrivacyPage />);
    fireEvent.click(screen.getByText('Clear Passwords'));
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'success', message: 'Passwords cleared' }]));
    expect(cleared()).toEqual(['passwords']);
  });

  it('deletes everything from the privacy page', async () => {
    render(<PrivacyPage />);
    fireEvent.click(screen.getByText('Clear All Browsing Data'));
    await waitFor(() => expect(store().toasts).toMatchObject([ALL_CLEARED]));
    expect(cleared()).toEqual([...TABLES]);
    expect(store().recentlyClosed).toEqual([]);
    // The precache is the app itself, not browsing data
    expect(deleteCache.mock.calls).toEqual([['google-fonts-cache']]);
  });

  it('deletes everything from the settings', async () => {
    render(<SettingsPage />);
    fireEvent.click(screen.getByText('Privacy & Security'));
    fireEvent.click(screen.getByText('Clear All Browsing Data'));
    await waitFor(() => expect(store().toasts).toMatchObject([ALL_CLEARED]));
    expect(cleared()).toEqual([...TABLES]);
    expect(deleteCache.mock.calls).toEqual([['google-fonts-cache']]);
  });

  it.each([['privacy page', PrivacyPage], ['settings', SettingsPage]])('reports a cache that cannot be deleted (%s)', async (_, Page) => {
    deleteCache.mockRejectedValueOnce(new Error('blocked'));
    render(<Page />);
    if (Page === SettingsPage) fireEvent.click(screen.getByText('Privacy & Security'));
    fireEvent.click(screen.getByText('Clear All Browsing Data'));
    await waitFor(() => expect(store().toasts).toMatchObject([
      { type: 'error', message: 'Cache could not be cleared. History and passwords cleared.' },
    ]));
    expect(cleared()).toEqual([...TABLES]);
  });

  // A page cannot delete what the browser around it keeps, so it must not say that it did
  it('offers only what eBrowser keeps, and says where the rest is', () => {
    render(<PrivacyPage />);
    const buttons = screen.getAllByRole('button').map(b => b.textContent?.trim()).filter(text => text?.startsWith('Clear'));
    expect(buttons).toEqual(['Clear History', 'Clear Cache', 'Clear Passwords', 'Clear All Browsing Data']);
    expect(screen.getByText(/^Cookies, form data and site permissions are kept by the browser/)).toBeTruthy();
  });

  it('waits for every cache before it reports a failure', async () => {
    let finish: (deleted: boolean) => void = () => {};
    const slow = new Promise<boolean>(resolve => { finish = resolve; });
    vi.stubGlobal('caches', {
      keys: async () => ['bad', 'slow'],
      delete: (name: string) => (name === 'bad' ? Promise.reject(new Error('blocked')) : slow),
    });
    const done = vi.fn();
    const result = clearBrowsingData(['Cache']).then(r => { done(); return r; });
    await new Promise(resolve => setTimeout(resolve, 20));
    expect(done).not.toHaveBeenCalled();
    finish(true);
    expect(await result).toEqual({ type: 'error', message: 'Cache could not be cleared' });
  });

  it('says that nothing was cleared when all of it failed', async () => {
    deleteCache.mockRejectedValueOnce(new Error('blocked'));
    for (const name of TABLES) vi.mocked(db[name].clear).mockRejectedValue(new Error('blocked'));
    render(<PrivacyPage />);
    fireEvent.click(screen.getByText('Clear All Browsing Data'));
    await waitFor(() => expect(store().toasts).toMatchObject([
      { type: 'error', message: 'History, cache and passwords could not be cleared' },
    ]));
  });

  it.each([['new tab page', NewTabPage], ['sidebar', Sidebar]])('empties the history on an open %s', async (_, View) => {
    const entry = { id: 1, url: 'https://a.example/x', title: 'Page A', visitedAt: new Date(), visitCount: 1 };
    vi.spyOn(historyDB, 'getRecent').mockResolvedValue([entry]);
    store().setSidebarPanel('history');
    render(<View />);
    await screen.findByText('Page A');
    await act(async () => { await clearBrowsingData(['Passwords']); });
    expect(screen.queryByText('Page A')).not.toBeNull();
    await act(async () => { await clearBrowsingData(['History']); });
    expect(screen.queryByText('Page A')).toBeNull();
  });

  it('empties the sidebar when the history page clears the history', async () => {
    const entry = { id: 1, url: 'https://a.example/x', title: 'Page A', visitedAt: new Date(), visitCount: 1 };
    vi.spyOn(historyDB, 'getRecent').mockResolvedValue([entry]);
    store().setSidebarPanel('history');
    render(<><Sidebar /><HistoryPage /></>);
    await waitFor(() => expect(screen.getAllByText('Page A')).toHaveLength(2));
    fireEvent.click(screen.getByText('Clear History'));
    await waitFor(() => expect(screen.queryByText('Page A')).toBeNull());
    expect(cleared()).toEqual(['history']);
  });

  it('empties a history page that is open in another tab', async () => {
    const entry = { id: 1, url: 'https://a.example', title: 'Page A', visitedAt: new Date(), visitCount: 1 };
    vi.spyOn(historyDB, 'getRecent').mockResolvedValue([entry]);
    render(<HistoryPage />);
    await screen.findByText('Page A');
    await act(async () => { await clearBrowsingData(['Passwords']); });
    expect(screen.queryByText('Page A')).not.toBeNull();
    await act(async () => { await clearBrowsingData(['History']); });
    expect(screen.queryByText('Page A')).toBeNull();
  });

  it('empties an unlocked passwords page that is open in another tab', async () => {
    const entry = { id: 1, url: 'https://a.example', username: 'ann', encryptedPassword: 'x', createdAt: new Date(), updatedAt: new Date() };
    vi.spyOn(passwordDB, 'getAll').mockResolvedValue([entry]);
    render(<PasswordsPage />);
    fireEvent.change(screen.getByPlaceholderText('Enter PIN'), { target: { value: '0000' } });
    fireEvent.click(screen.getByText('Unlock Vault'));
    await screen.findByText('ann');
    await act(async () => { await clearBrowsingData(['History']); });
    expect(screen.queryByText('ann')).not.toBeNull();
    await act(async () => { await clearBrowsingData(['Passwords']); });
    expect(screen.queryByText('ann')).toBeNull();
  });

  it('keeps a page as it is when the deletion fails', async () => {
    const entry = { id: 1, url: 'https://a.example', title: 'Page A', visitedAt: new Date(), visitCount: 1 };
    vi.spyOn(historyDB, 'getRecent').mockResolvedValue([entry]);
    vi.mocked(db.history.clear).mockRejectedValue(new Error('blocked'));
    render(<HistoryPage />);
    await screen.findByText('Page A');
    await act(async () => { await clearBrowsingData(['History']); });
    expect(screen.queryByText('Page A')).not.toBeNull();
  });

  it('deletes nothing when the question is answered with no', () => {
    vi.mocked(confirm).mockReturnValue(false);
    render(<PrivacyPage />);
    fireEvent.click(screen.getByText('Clear All Browsing Data'));
    fireEvent.click(screen.getByText('Clear History'));
    expect(cleared()).toEqual([]);
    expect(store().toasts).toEqual([]);
  });

  it('reports a failure', async () => {
    vi.mocked(db.history.clear).mockRejectedValue(new Error('blocked'));
    render(<PrivacyPage />);
    fireEvent.click(screen.getByText('Clear History'));
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'error' }]));
  });
});
