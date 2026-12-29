import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import type { ReactNode } from 'react';
import { render, screen } from '@testing-library/react';

vi.mock('framer-motion', () => ({
  motion: { div: ({ children }: { children?: ReactNode }) => <div>{children}</div> },
}));

vi.mock('@/store/browserStore', () => ({
  useBrowserStore: () => ({
    gpsLocation: { latitude: 52.5, longitude: 13.4, accuracy: 10, altitude: null, speed: null, heading: null },
    settings: { enableGeolocation: true },
    setGpsLocation: vi.fn(),
    addToast: vi.fn(),
  }),
}));

import GPSPage from './GPSPage';

const HOURS = Array.from({ length: 48 }, (_, h) => {
  const day = h < 24 ? '2026-12-27' : '2026-12-28';
  return `${day}T${String(h % 24).padStart(2, '0')}:00`;
});

/** An Open-Meteo forecast in which the humidity of hour n is (40 + n)%. */
function forecast(weathercode: number, time: string) {
  return {
    current_weather: { time, temperature: 6.6, windspeed: 15.8, weathercode },
    hourly: { time: HOURS, relativehumidity_2m: HOURS.map((_, h) => 40 + h) },
  };
}

function showWeather(weathercode: number, time = '2026-12-27T14:15') {
  vi.mocked(fetch).mockImplementation(async (url) => ({
    json: async () => (String(url).includes('open-meteo') ? forecast(weathercode, time) : {}),
  }) as Response);
  render(<GPSPage />);
}

describe('GPSPage weather', () => {
  beforeEach(() => {
    vi.stubGlobal('fetch', vi.fn());
  });
  afterEach(() => {
    vi.unstubAllGlobals();
  });

  // The codes and their meaning are from the table in https://open-meteo.com/en/docs
  it.each([
    [0, 'Clear Sky'],
    [2, 'Partly Cloudy'],
    [3, 'Overcast'],
    [45, 'Foggy'],
    [48, 'Foggy'],
    [51, 'Drizzle'],
    [55, 'Drizzle'],
    [57, 'Freezing Drizzle'],
    [61, 'Rain'],
    [65, 'Rain'],
    [67, 'Freezing Rain'],
    [71, 'Snow'],
    [75, 'Snow'],
    [77, 'Snow Grains'],
    [81, 'Rain Showers'],
    [85, 'Snow Showers'],
    [95, 'Thunderstorm'],
    [99, 'Thunderstorm with Hail'],
  ])('shows code %i as %s', async (code, condition) => {
    showWeather(code);
    await screen.findByText('Local Weather');
    expect(screen.getByText(condition)).toBeInTheDocument();
  });

  it.each([
    ['2026-12-27T00:00', 40],
    ['2026-12-27T14:15', 54],
    ['2026-12-27T23:45', 63],
  ])('shows the humidity of the current hour at %s', async (time, humidity) => {
    showWeather(0, time);
    await screen.findByText('Local Weather');
    expect(screen.getByText(`Humidity: ${humidity}%`)).toBeInTheDocument();
  });
});
