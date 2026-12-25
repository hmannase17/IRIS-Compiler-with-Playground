export const examples = [
    {
        title: 'Hello, IRIS',
        code: `start -> int() {
    print("Hello, IRIS!");
    return 0;
}
`,
    },
    {
        title: 'Variables',
        code: `start -> int() {
    int count = 4;
    count = count + 1;
    print(count);
    return 0;
}
`,
    },
    {
        title: 'If statement',
        code: `start -> int() {
    int score = 85;
    if (score > 70) {
        print("Passed");
    }
    return 0;
}
`,
    },
    {
        title: 'For loop',
        code: `start -> int() {
    for (int i = 0; i < 4; i++) {
        print(i);
    }
    return 0;
}
`,
    },
    {
        title: 'Functions',
        code: `larger -> int(int a, int b) {
    if (a > b) {
        return a;
    }
    return b;
}

start -> int() {
    print(larger(3, 7));
    return 0;
}
`,
    },
    {
        title: 'Multiplication table',
        code: `start -> int() {
    int number = 7;
    print("Multiplication table for 7");
    for (int i = 1; i <= 10; i++) {
        print(number * i);
    }
    return 0;
}
`,
    },
    {
        title: 'Fibonacci sequence',
        code: `fibonacci -> int(int index) {
    int current = 0;
    int next = 1;
    for (int i = 0; i < index; i++) {
        int sum = current + next;
        current = next;
        next = sum;
    }
    return current;
}

start -> int() {
    for (int index = 0; index < 12; index++) {
        print(fibonacci(index));
    }
    return 0;
}
`,
    },
    {
        title: 'Prime numbers',
        code: `isPrime -> int(int number) {
    if (number < 2) {
        return 0;
    }
    int divisor = 2;
    while (divisor * divisor <= number) {
        int quotient = number / divisor;
        if (quotient * divisor == number) {
            return 0;
        }
        divisor++;
    }
    return 1;
}

start -> int() {
    for (int number = 2; number <= 50; number++) {
        if (isPrime(number) == 1) {
            print(number);
        }
    }
    return 0;
}
`,
    },
]
