int get_status(int x)
{
    return x + 100;
}

int mock_status(int x)
{
    printf("[LOG] Request: %d\n", x);
    return 0;
}

int main()
{
    printf("Result: %d\n", get_status(10));
    return 0;
}
