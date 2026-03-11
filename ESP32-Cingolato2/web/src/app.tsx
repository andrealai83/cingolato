import { useState, useRef } from 'preact/hooks';
import { Joystick } from 'react-joystick-component';
import { Card } from './components/card/card';
import { Status } from './components/status/status';
import { Button } from './components/button/button';

const sendDriveCommand = async (x: number, y: number) => {
  try { 
    await fetch(`/motor/drive?x=${x}&y=${y}`, {
      method: 'POST'
    });
  } catch (e) {
    console.error(e);
  }
};

const sendDriverBennaCommand = async (updown: number) => {
  try { 
    await fetch(`/motor/benna?updown=${updown}`, {
      method: 'POST'
    });
  } catch (e) {
    console.error(e);
  }
};

export function App() { 
  const lastSentTime = useRef<number>(0);

  const handleJoystickMove = (event: any) => {
    const now = Date.now();
      
    if (now - lastSentTime.current > 100) {
      lastSentTime.current = now; 
      const valX = Math.round(event.x * 100); 
      const valY = Math.round(event.y * 100);

      sendDriveCommand(valX, valY);
    }
  };

  const bennaUP = () => {
    sendDriverBennaCommand(1);  
  };

  const bennaDOWN = () => {
    sendDriverBennaCommand(-1); 
  }

  const handleJoystickStop = () => {
    sendDriveCommand(0, 0);
  };
 
  const btnStyle = {
    padding: '15px 30px',
    fontSize: '18px',
    cursor: 'pointer',
    minWidth: '120px',
    fontWeight: 'bold'
  };

  return (
    <main>
      <Card title={<>Cingolato Proporzionale <Status /></>}>
        <hr />
         
        <div style={{ 
            display: 'flex', 
            justifyContent: 'center', 
            alignItems: 'center', 
            padding: '20px 0',
            gap: '40px'  
        }}>
           
          <Joystick 
            size={120} 
            sticky={false} 
            baseColor="#EEEEEE" 
            stickColor="#BBBBBB" 
            throttle={100}
            move={handleJoystickMove} 
            stop={handleJoystickStop} 
          />
 
          <div style={{ display: 'flex', flexDirection: 'column', gap: '20px' }}>
             
            <button style={{...btnStyle, backgroundColor: '#4CAF50', color: 'white', border: 'none', borderRadius: '8px'}} onClick={bennaUP}>
              SU ▲
            </button>

            <button style={{...btnStyle, backgroundColor: '#f44336', color: 'white', border: 'none', borderRadius: '8px'}} onClick={bennaDOWN}>
              GIU ▼
            </button>
            
          </div>

        </div> 
      </Card>
    </main>
  );
}