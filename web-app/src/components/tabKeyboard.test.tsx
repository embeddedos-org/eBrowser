import { beforeEach, describe, expect, it } from 'vitest';
import { fireEvent, render, screen } from '@testing-library/react';
import '@/i18n/config';
import TabBar from './TabBar';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

describe('tabs and the keyboard', () => {
  beforeEach(() => {
    store().openTab('https://a.test/');
    render(<TabBar />);
  });

  it('can be reached with the Tab key', () => {
    for (const tab of screen.getAllByRole('tab')) expect(tab.tabIndex).toBe(0);
  });

  it('are activated with Enter and Space', () => {
    const [first, second] = store().tabs;
    fireEvent.keyDown(screen.getAllByRole('tab')[0], { key: 'Enter' });
    expect(store().activeTabId).toBe(first.id);
    fireEvent.keyDown(screen.getAllByRole('tab')[1], { key: ' ' });
    expect(store().activeTabId).toBe(second.id);
  });

  it('are not activated by a key on their close button', () => {
    const active = store().activeTabId;
    fireEvent.keyDown(screen.getAllByLabelText('Close Tab')[0], { key: 'Enter' });
    expect(store().activeTabId).toBe(active);
  });
});
