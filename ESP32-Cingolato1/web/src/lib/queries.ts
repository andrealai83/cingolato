import { Config } from '../types/config';
import { Position } from '../types/position';
import { Status } from '../types/status';
import { moveGCode } from './gcode';
import { post, get } from './http-client';
import { isToolLowered } from './gcode';

function sendGCode(g: string | string[]) {
  const gcode = Array.isArray(g) ? g.join('\n') : g;
  return post('/gcode', { gcode });
}
 
// Queries
export function getStatus(options?: RequestInit): Promise<Status> {
  return get<Status>('/status', options);
}

export function getConfig(): Promise<Config> {
  return get<Config>('/config');
}

export const motorForward = () =>
  fetch('/motor/forward', { method: 'POST' });

export const motorReverse = () =>
  fetch('/motor/reverse', { method: 'POST' });

export const motorLeft = () =>
  fetch('/motor/left', { method: 'POST' });

export const motorRight = () =>
  fetch('/motor/right', { method: 'POST' });

export const motorStop = () =>
  fetch('/motor/stop', { method: 'POST' });

export const setMotorSpeed = (value: number) =>
  fetch(`/motor/speed?value=${value}`, { method: 'POST' });
