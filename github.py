import requests
import json
import time
from requests.exceptions import Timeout, RequestException


followers = []

i = 0
max_retries = 3  # максимальное количество попыток
retry_delay = 20  # задержка между попытками

while(True):
    for attempt in range(max_retries):
        try:
            followers_req = requests.get('https://api.github.com/users/ksn38/followers?page=' + str(i)).text
            break  # если успешно, выходим из цикла
        except Timeout:
            print(f'Запрос превысил время ожидания, попытка {attempt + 1}...')
            if attempt < max_retries - 1:
                time.sleep(retry_delay)
            else:
                print('Достигнуто максимальное количество попыток, запрос не удался')
                response = None
                break
        except RequestException as e:
            print(f'Ошибка сетевого запроса: {e}')
            response = None
            break
    if len(followers_req) > 3:
        followers.extend([i['login'] for i in json.loads(followers_req)])
        i += 1
        time.sleep(1)
        #print(i)
    else:
        break

following = []

i = 0
while(True):
    for attempt in range(max_retries):
        try:
            following_req = requests.get('https://api.github.com/users/ksn38/following?page=' + str(i)).text
            break  # если успешно, выходим из цикла
        except Timeout:
            print(f'Запрос превысил время ожидания, попытка {attempt + 1}...')
            if attempt < max_retries - 1:
                time.sleep(retry_delay)
            else:
                print('Достигнуто максимальное количество попыток, запрос не удался')
                response = None
                break
        except RequestException as e:
            print(f'Ошибка сетевого запроса: {e}')
            response = None
            break
    if len(following_req) > 3:
        following.extend([i['login'] for i in json.loads(following_req)])
        i += 1
        time.sleep(1)
        #print(i)
    else:
        break

unfollow = set(following) - set(followers)
follow = (set(followers) - set(following))

for i in unfollow:
    if i not in {"ArtemOnigiri", "jazzband"}:
        print('-', i)

for i in follow:
	print('+', i)
