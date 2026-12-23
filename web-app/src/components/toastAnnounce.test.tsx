import { beforeEach, describe, expect, it } from 'vitest';
import { act, render, screen } from '@testing-library/react';
import ToastContainer from './ToastContainer';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

describe('messages for screen readers', () => {
  it('appear in a live region that is on the page before the message', () => {
    render(<ToastContainer />);
    const region = screen.getByRole('status');
    expect(region).toBeEmptyDOMElement();
    act(() => store().addToast({ type: 'error', message: 'Location error' }));
    expect(region).toHaveTextContent('Location error');
  });
});
