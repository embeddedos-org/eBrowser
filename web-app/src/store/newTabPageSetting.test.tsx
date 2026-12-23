import { beforeEach, describe, expect, it } from 'vitest';
import { fireEvent, render, screen } from '@testing-library/react';
import SettingsPage from '@/components/pages/SettingsPage';
import { useBrowserStore } from './browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

const url = () => store().getActiveTab()?.url;

describe('New Tab Page setting', () => {
  it('opens a blank page', () => {
    store().updateSettings({ newTabPage: 'blank' });
    store().openTab();
    expect(url()).toBe('about:blank');
  });

  it('opens the custom URL entered in the settings', () => {
    store().updateSettings({ newTabPage: 'custom' });
    render(<SettingsPage />);
    fireEvent.change(screen.getByPlaceholderText('https://example.com'), { target: { value: 'start.test' } });
    store().openTab();
    expect(url()).toBe('https://start.test/');
  });

  it('opens the eBrowser page by default and when the custom URL is empty', () => {
    store().openTab();
    expect(url()).toBe('about:newtab');
    store().updateSettings({ newTabPage: 'custom' });
    store().openTab();
    expect(url()).toBe('about:newtab');
  });

  it('does not change a tab that is opened with an address', () => {
    store().updateSettings({ newTabPage: 'blank' });
    store().openTab('https://a.test/');
    expect(url()).toBe('https://a.test/');
  });
});
