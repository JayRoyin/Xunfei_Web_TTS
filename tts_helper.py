#!/usr/bin/env python3
"""
Xunfei TTS Python Helper
This script is called by the C++ program to perform TTS synthesis
"""

import sys
import json
import base64
import hmac
import hashlib
import time
import argparse
from urllib.parse import quote
import websocket

def generate_auth_url(host, api_key, api_secret):
    path = "/v2/tts"
    date = time.strftime('%a, %d %b %Y %H:%M:%S GMT', time.gmtime())
    
    signature_origin = f'host: {host}\ndate: {date}\nGET {path} HTTP/1.1'
    signature_sha = hmac.new(api_secret.encode(), signature_origin.encode(), hashlib.sha256).digest()
    signature = base64.b64encode(signature_sha).decode()
    
    auth_origin = f'api_key="{api_key}", algorithm="hmac-sha256", headers="host date request-line", signature="{signature}"'
    authorization = base64.b64encode(auth_origin.encode()).decode()
    
    url = f'wss://{host}{path}?authorization={quote(authorization)}&host={quote(host)}&date={quote(date)}'
    return url

def synthesize(text, app_id, api_key, api_secret, voice_name, speed, volume, pitch, audio_format, sample_rate, output_file):
    host = "tts-api.xfyun.cn"
    url = generate_auth_url(host, api_key, api_secret)
    
    # Connect
    ws = websocket.create_connection(url, timeout=30)
    
    # Build request - add tte for text encoding and sfl for mp3 streaming
    business_params = {
        'aue': audio_format,
        'vcn': voice_name,
        'speed': speed,
        'volume': volume,
        'pitch': pitch,
        'auf': f'audio/L16;rate={sample_rate}',
        'tte': 'UTF8'  # CRITICAL: text encoding - must match actual text encoding
    }
    
    # Add sfl parameter for mp3 streaming
    if audio_format == 'lame':
        business_params['sfl'] = 1
    
    request = {
        'common': {'app_id': app_id},
        'business': business_params,
        'data': {
            'status': 2,
            'text': base64.b64encode(text.encode('utf-8')).decode('utf-8')
        }
    }
    
    # Send request
    ws.send(json.dumps(request))
    
    # Collect audio data
    all_audio = b''
    
    while True:
        response = ws.recv()
        if not response:
            break
            
        data = json.loads(response)
        
        # Check for error
        if data.get('code', 0) != 0:
            print(f"Error: {data.get('message', 'Unknown error')}", file=sys.stderr)
            ws.close()
            return False
            
        # Get audio data
        if 'data' in data and data['data']:
            audio = data['data'].get('audio', '')
            if audio:
                all_audio += base64.b64decode(audio)
            
            # Check if complete
            if data['data'].get('status') == 2:
                break
    
    ws.close()
    
    # Write to file
    with open(output_file, 'wb') as f:
        f.write(all_audio)
    
    print(f"Audio saved to: {output_file} ({len(all_audio)} bytes)")
    return True

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Xunfei TTS Helper')
    parser.add_argument('--text', help='Text to synthesize')
    parser.add_argument('--textfile', help='Text file to synthesize')
    parser.add_argument('--appid', required=True, help='APP ID')
    parser.add_argument('--apikey', required=True, help='API Key')
    parser.add_argument('--apisecret', required=True, help='API Secret')
    parser.add_argument('--voice', default='x4_xiaoyan', help='Voice name')
    parser.add_argument('--speed', type=int, default=50, help='Speed')
    parser.add_argument('--volume', type=int, default=50, help='Volume')
    parser.add_argument('--pitch', type=int, default=50, help='Pitch')
    parser.add_argument('--format', default='raw', help='Audio format')
    parser.add_argument('--rate', type=int, default=16000, help='Sample rate')
    parser.add_argument('--output', required=True, help='Output file')
    
    args = parser.parse_args()
    
    # Get text from file or command line
    if args.textfile:
        with open(args.textfile, 'r', encoding='utf-8') as f:
            text = f.read().strip()
    elif args.text:
        text = args.text
    else:
        print("Error: Either --text or --textfile must be provided", file=sys.stderr)
        sys.exit(1)
    
    success = synthesize(
        text,
        args.appid,
        args.apikey,
        args.apisecret,
        args.voice,
        args.speed,
        args.volume,
        args.pitch,
        args.format,
        args.rate,
        args.output
    )
    
    sys.exit(0 if success else 1)
