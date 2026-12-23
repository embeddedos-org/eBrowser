import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen, waitFor } from '@testing-library/react';
import '@/i18n/config';
import PrivacyPage from './PrivacyPage';
import SettingsPage from './SettingsPage';
import { db } from '@/utils/database';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

const TABLES = ['history', 'cookies', 'passwords', 'searchSuggestions', 'sitePermissions'] as const;
const cleared = () => TABLES.filter(name => vi.mocked(db[name].clear).mock.calls.length > 0);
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
    await waitFor(() => expect(store().toasts).toHaveLength(1));
    expect(cleared()).toEqual([...TABLES]);
    expect(store().recentlyClosed).toEqual([]);
    // The precache is the app itself, not browsing data
    expect(deleteCache.mock.calls).toEqual([['google-fonts-cache']]);
  });

  it('deletes everything from the settings', async () => {
    render(<SettingsPage />);
    fireEvent.click(screen.getByText('Privacy & Security'));
    fireEvent.click(screen.getByText('Clear All Browsing Data'));
    await waitFor(() => expect(store().toasts).toHaveLength(1));
    expect(cleared()).toEqual([...TABLES]);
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
