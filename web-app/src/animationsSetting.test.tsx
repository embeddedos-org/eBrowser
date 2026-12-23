import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render, screen } from '@testing-library/react';
import { useReducedMotionConfig } from 'framer-motion';
import '@/i18n/config';
import App from './App';
import { useBrowserStore } from '@/store/browserStore';

vi.mock('@/components/BrowserShell', () => ({ default: function Probe() {
  return <p>{useReducedMotionConfig() ? 'reduced' : 'animated'}</p>;
} }));

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().updateSettings({ theme: 'light' }); // jsdom has no matchMedia for the system theme
  store().setActiveTab(store().tabs[0].id);
});

describe('Animations setting', () => {
  it('turns animations and transitions off and on', () => {
    render(<App />);
    expect(screen.getByText('animated')).toBeInTheDocument();
    act(() => store().updateSettings({ enableAnimations: false }));
    expect(screen.getByText('reduced')).toBeInTheDocument();
    expect(document.documentElement).toHaveClass('no-transitions');
    act(() => store().updateSettings({ enableAnimations: true }));
    expect(screen.getByText('animated')).toBeInTheDocument();
    expect(document.documentElement).not.toHaveClass('no-transitions');
  });
});
