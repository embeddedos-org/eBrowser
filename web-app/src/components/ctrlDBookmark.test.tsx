import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, fireEvent, render, screen, waitFor } from '@testing-library/react';
import '@/i18n/config';
import Toolbar from './Toolbar';
import { useBrowserStore } from '@/store/browserStore';
import { bookmarkDB } from '@/utils/database';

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

const pressCtrlD = () => fireEvent.keyDown(window, { key: 'd', ctrlKey: true });

describe('Ctrl+D', () => {
  beforeEach(() => { vi.clearAllMocks(); });

  it('adds a bookmark for the page, and removes it again', async () => {
    store().navigateTo('https://a.test/');
    render(<Toolbar />);
    expect(pressCtrlD()).toBe(false);
    await waitFor(() => expect(bookmarkDB.add).toHaveBeenCalledWith(expect.objectContaining({ url: 'https://a.test/' })));
    await screen.findByTitle('Remove Bookmark');
    vi.mocked(bookmarkDB.getByUrl).mockResolvedValue({ id: 7, url: 'https://a.test/', title: 'A', createdAt: new Date() });
    pressCtrlD();
    await waitFor(() => expect(bookmarkDB.delete).toHaveBeenCalledWith(7));
  });

  // After a slow render, React lets the browser handle events before it runs the effects. A Ctrl+D
  // at that moment must act on the star that is shown.
  it('removes the bookmark when Ctrl+D follows right after a slow render', async () => {
    vi.mocked(bookmarkDB.getByUrl).mockResolvedValue({ id: 7, url: 'https://a.test/', title: 'A', createdAt: new Date() });
    store().navigateTo('https://a.test/');
    render(<Toolbar />);
    await act(async () => {});
    // Not fireEvent: it makes React finish its work first
    const press = () => window.dispatchEvent(new KeyboardEvent('keydown', { key: 'd', ctrlKey: true }));
    const observer = new MutationObserver(() => {
      if (!screen.queryByTitle('Remove Bookmark')) return;
      observer.disconnect();
      press();
    });
    observer.observe(document.body, { subtree: true, childList: true, attributes: true });
    let now = performance.now();
    const clock = vi.spyOn(performance, 'now').mockImplementation(() => (now += 10)); // every step takes 10 ms
    try {
      press();
      await waitFor(() => expect(bookmarkDB.delete).toHaveBeenCalledWith(7));
      expect(bookmarkDB.add).toHaveBeenCalledTimes(1);
    } finally {
      observer.disconnect();
      clock.mockRestore();
    }
  });

  it('does not bookmark internal pages', () => {
    render(<Toolbar />);
    pressCtrlD();
    expect(bookmarkDB.add).not.toHaveBeenCalled();
  });
});
