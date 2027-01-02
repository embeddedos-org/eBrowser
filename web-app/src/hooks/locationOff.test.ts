import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { act, renderHook } from '@testing-library/react';
import { useGPS } from './useGPS';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

const coords = { latitude: 1, longitude: 2, accuracy: 3, altitude: null, altitudeAccuracy: null, heading: null, speed: null } as GeolocationCoordinates;

afterEach(() => { Reflect.deleteProperty(navigator, 'geolocation'); });

describe('turning Location Access off', () => {
  it('forgets the last position', () => {
    const geolocation = {
      getCurrentPosition: vi.fn((success: (p: { coords: GeolocationCoordinates }) => void) => success({ coords })),
      watchPosition: vi.fn(() => 1),
      clearWatch: vi.fn(),
    };
    Object.defineProperty(navigator, 'geolocation', { configurable: true, value: geolocation });
    renderHook(() => useGPS());
    expect(store().gpsLocation).toMatchObject({ latitude: 1 });
    act(() => store().updateSettings({ enableGeolocation: false }));
    expect(geolocation.clearWatch).toHaveBeenCalledWith(1);
    expect(store().gpsLocation).toBeUndefined();
  });
});
