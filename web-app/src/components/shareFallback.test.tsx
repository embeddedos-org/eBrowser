import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen, waitFor } from '@testing-library/react';
import '@/i18n/config';
import BrowserMenu from './BrowserMenu';
import { useBrowserStore } from '@/store/browserStore';

vi.mock('@/utils/database', () => ({
  bookmarkDB: {
    isBookmarked: vi.fn(async () => false),
    search: vi.fn(async () => []),
    getAll: vi.fn(async () => []),
    getByUrl: vi.fn(async () => undefined),
    add: vi.fn(async () => 1),
    update: vi.fn(async () => 1),
    delete: vi.fn(async () => undefined),
  },
  historyDB: {
    getRecent: vi.fn(async () => []),
    search: vi.fn(async () => []),
    add: vi.fn(async () => undefined),
    clear: vi.fn(async () => undefined),
    deleteEntry: vi.fn(async () => undefined),
  },
  downloadDB: { getAll: vi.fn(async () => []) },
  readingListDB: { getAll: vi.fn(async () => []), add: vi.fn(async () => 1) },
  passwordDB: { getAll: vi.fn(async () => []) },
  onDataChange: () => () => {},
}));

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

afterEach(() => {
  Reflect.deleteProperty(navigator, 'share');
  Reflect.deleteProperty(navigator, 'clipboard');
});
const define = (name: 'share' | 'clipboard', value: unknown) =>
  Object.defineProperty(navigator, name, { configurable: true, value });

const share = () => {
  store().navigateTo('https://a.test/');
  render(<BrowserMenu onClose={vi.fn()} />);
  fireEvent.click(screen.getByText('Share'));
};

describe('Share', () => {
  it('copies the address where the browser cannot share', async () => {
    const writeText = vi.fn(async () => undefined);
    define('clipboard', { writeText });
    share();
    expect(writeText).toHaveBeenCalledWith('https://a.test/');
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'success' }]));
  });

  it('uses the share dialog where there is one, and is quiet when it is cancelled', async () => {
    const dialog = vi.fn(async () => { throw new DOMException('cancelled', 'AbortError'); });
    define('share', dialog);
    share();
    expect(dialog).toHaveBeenCalledTimes(1);
    await new Promise(r => setTimeout(r));
    expect(store().toasts).toEqual([]);
  });
});
